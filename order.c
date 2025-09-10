#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "util.h"
#include "inventory.h"
#include "order.h"

struct Order *orders = NULL;
int num_orders = 0;
int orders_capacity = 0;

struct Order *ongoing_order = NULL;
int ongoing_order_items_capacity = 0;

void reset_order_data() {
    if (orders) {
        for (int i = 0; i < num_orders; i++) {
            free(orders[i].items);
            free(orders[i].customer_name);
            free(orders[i].customer_email);
        }
        free(orders);
        orders = NULL;
    }
    num_orders = 0;
    orders_capacity = 0;

    if (ongoing_order) {
        free(ongoing_order->items);
        free(ongoing_order);
        ongoing_order = NULL;
    }
    ongoing_order_items_capacity = 0;
}

void sort_order_data() {
    for (int i = 0; i < num_orders; i++) {
        int swapped = 0;
        for (int j = 0; j < num_orders - i - 1; j++) {
            if (orders[j].id > orders[j+1].id) {
                struct Order tmp = orders[j];
                orders[j] = orders[j+1];
                orders[j+1] = tmp;
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

int search_order_id(int id) {
    int lb = 0;
    int ub = num_orders - 1;

    while (lb <= ub) {
        int i = (lb + ub) / 2;

        if (orders[i].id == id) {
            return i;
        } else if (orders[i].id > id) {
            ub = i-1;
        } else {
            lb = i+1;
        }
    }

    return -1;
}

int load_orders() {
    FILE *f = fopen(ORDER_FILE, "r");
    if (f == NULL) {
        printf("Warning: File '%s' does not exist\n", ORDER_FILE);
        return 1;
    }

    int lines = count_lines(f) - 1;
    orders_capacity = lines;
    orders = malloc(orders_capacity * sizeof(struct Order));

    const char header[] = "OrderID, OrderTime, CustomerName, CustomerEmail";
    char buf[sizeof(header)+1];
    fgets(buf, sizeof(header)+1, f);
    if (buf[sizeof(header)-1] == '\n') buf[sizeof(header)-1] = '\0';
    if (strcmp(header, buf) != 0) {
        fprintf(stderr, "Invalid header in file '%s'. Expected '%s'.\n", ORDER_FILE, header);
        fclose(f);
        return 0;
    }

    for (int i = 0; i < lines; i++) {
        int id;
        int res = read_fmt(f, "%d", &id, 1);
        if (res == -1) break; // EOF
        if (res == 0 || !find_next_comma(f)) {
            fprintf(stderr, "Invalid data for order %d.\n", num_orders + 1);
            fclose(f);
            return 0;
        }

        time_t time;
        // Use PRIi64 to make it platform agnostic 
        if (!read_fmt(f, "%" PRIi64, &time, 0) || !find_next_comma(f)) {
            fprintf(stderr, "Invalid data for order %d.\n", num_orders + 1);
            fclose(f);
            return 0;
        }

        char *name = read_string(f);
        if (!find_next_comma(f)) {
            fprintf(stderr, "Invalid data for order %d.\n", num_orders + 1);
            fclose(f);
            return 0;
        }

        char *email = read_string(f);

        if (!end_of_line(f)) {
            fprintf(stderr, "Invalid data for order %d.\n", num_orders + 1);
            fclose(f);
            return 0;
        }

        struct Order order = {id, NULL, 0, time, name, email};
        orders[num_orders++] = order;
    }

    fclose(f);
    sort_order_data();
    return 1;
}

int load_order_items() {
    FILE *f = fopen(ORDER_ITEMS_FILE, "r");
    if (f == NULL) {
        printf("Warning: File '%s' does not exist\n", ORDER_ITEMS_FILE);
        return 1;
    }

    int lines = count_lines(f) - 1;
    int avg_items = lines / (num_orders > 0 ? num_orders : 1) + 1;
    
    const char header[] = "OrderID, ProductID, Quantity, ItemPrice";
    char buf[sizeof(header)+1];
    fgets(buf, sizeof(header)+1, f);
    if (buf[sizeof(header)-1] == '\n') buf[sizeof(header)-1] = '\0';
    if (strcmp(header, buf) != 0) {
        fprintf(stderr, "Invalid header in file '%s'. Expected '%s'.\n", ORDER_ITEMS_FILE, header);
        fclose(f);
        return 0;
    }

    int *capacities = calloc(num_orders, sizeof(int));

    int item_number = 1;
    while (!feof(f)) {
        int order_id;
        int res = read_fmt(f, "%d", &order_id, 1);
        if (res == -1) break; // EOF
        if (res == 0 || !find_next_comma(f)) {
            fprintf(stderr, "Invalid data for order item %d.\n", item_number);
            fclose(f);
            free(capacities);
            return 0;
        }

        int product_id;
        if (!read_fmt(f, "%d", &product_id, 0) || !find_next_comma(f)) {
            fprintf(stderr, "Invalid data for order item %d.\n", item_number);
            fclose(f);
            free(capacities);
            return 0;
        }

        int quantity;
        if (!read_fmt(f, "%d", &quantity, 0) || !find_next_comma(f)) {
            fprintf(stderr, "Invalid data for order item %d.\n", item_number);
            fclose(f);
            free(capacities);
            return 0;
        }

        int price;
        if (!read_fmt(f, "%d", &price, 0) || !end_of_line(f)) {
            fprintf(stderr, "Invalid data for order item %d.\n", item_number);
            fclose(f);
            free(capacities);
            return 0;
        }

        int i = search_order_id(order_id);
        if (i != -1) {
            struct OrderItem item = {product_id, quantity, price};
            
            if (orders[i].num_items == capacities[i]) {
                if (orders[i].num_items == 0) {
                    capacities[i] = avg_items;
                    orders[i].items = malloc(capacities[i] * sizeof(struct OrderItem));
                } else {
                    capacities[i] *= 2;
                    orders[i].items = realloc(orders[i].items, capacities[i] * sizeof(struct OrderItem));
                }
            }

            orders[i].items[orders[i].num_items++] = item;
            item_number++;
        }
    }

    fclose(f);
    free(capacities);
    return 1;
}

int load_billing_history() {
    reset_order_data();
    if (!load_orders()) {
        reset_order_data();
        return 0;
    }
    if (!load_order_items()) {
        reset_order_data();
        return 0;
    }
    return 1;
}

struct Order *get_billing_history(int *n) {
    if (n != NULL) *n = num_orders;
    return orders;
}

struct Order *get_order_by_id(int id) {
    int i = search_order_id(id);
    if (i == -1) return NULL;
    return &(orders[i]);
}

int start_order() {
    if (ongoing_order == NULL) {
        ongoing_order = malloc(sizeof(struct Order));

        ongoing_order_items_capacity = 5;
        ongoing_order->items = malloc(ongoing_order_items_capacity * sizeof(struct OrderItem));
    }
    ongoing_order->num_items = 0;

    if (num_orders == 0) return (ongoing_order->id = 1);
    return (ongoing_order->id = orders[num_orders-1].id + 1);
}

int add_item(int item_id, int quantity) {
    struct Product *p = get_product_by_id(item_id);
    if (p == NULL) return 0;
    if (p->stock < quantity) return 0;

    if (ongoing_order->num_items == ongoing_order_items_capacity) {
        ongoing_order_items_capacity *= 2;
        ongoing_order->items = realloc(ongoing_order->items, ongoing_order_items_capacity);
    }

    for (int i = 0; i < ongoing_order->num_items; i++) {
        if (ongoing_order->items[i].id == item_id) {
            ongoing_order->items[i].quantity += quantity;
            return 1;
        }
    }

    struct OrderItem item = {item_id, quantity, p->price};
    ongoing_order->items[(ongoing_order->num_items)++] = item;

    return 1;
}

int summarize_order(FILE *f) {
    if (ongoing_order == NULL || ongoing_order->items == NULL) return -1;

    int total = 0;

    // Find maximum lengths for alignment
    int max_name_len = 0;
    int max_qty_len = 0;

    // Cache products for use when printing
    struct Product **products = malloc(ongoing_order->num_items * sizeof(struct Product*));

    for (int i = 0; i < ongoing_order->num_items; i++) {
        struct OrderItem item = ongoing_order->items[i];
        total += item.price * item.quantity;

        struct Product *p = get_product_by_id(item.id);
        if (p == NULL) {
            free(products);
            return -1;
        }
        products[i] = p;

        // Print quantity into string to determine string length for alignment
        char buf[32];
        snprintf(buf, 32, "%d", item.quantity);
        int qty_len = strnlen(buf, 32);
        if (qty_len > max_qty_len) max_qty_len = qty_len;

        int name_len = strlen(p->name);
        if (name_len > max_name_len) max_name_len = name_len;
    }

    if (f == NULL) {
        free(products);
        return total;
    }

    char buf[32];
    snprintf(buf, 32, "%d", total);
    int max_price_len = strnlen(buf, 32);

    fprintf(f, "\nOrder Summary\n");
    for (int i = 0; i < ongoing_order->num_items; i++) {
        struct OrderItem item = ongoing_order->items[i];

        // Print format string into fmt to set dynamic padding for quantity and product name
        // fmt = "%<max_qty_len>d x    %-<max_name_len>s      -    %<max_price_len>d INR\n"
        char fmt[64];
        snprintf(fmt, 64, "%%%dd x    %%-%ds      -    %%%dd INR\n", max_qty_len, max_name_len, max_price_len);

        fprintf(f, fmt, item.quantity, products[i]->name, item.price * item.quantity);
    }
    for (int i = 0; i < max_qty_len + max_name_len + max_price_len + 21; i++) {
        fputc('=', f);
    }

    char fmt[64];
    snprintf(fmt, 64, "\n%%%ds      -    %%%dd INR\n", max_qty_len + max_name_len + 6, max_price_len);
    fprintf(f, fmt, "Total", total);

    free(products);
    return total;
}


int complete_order(char *customer_name, char *customer_email) {
    if (ongoing_order->num_items == 0) return 0;

    ongoing_order->time = time(NULL);
    ongoing_order->customer_name = customer_name;
    ongoing_order->customer_email = customer_email;

    if (num_orders == orders_capacity) {
        orders_capacity += 25;
        if (orders_capacity == 25) {
            orders = malloc(orders_capacity * sizeof(struct Order));
        } else {
            orders = realloc(orders, orders_capacity * sizeof(struct Order));
        }
    }

    struct Order order = (orders[num_orders++] = *ongoing_order);
    free(ongoing_order);
    ongoing_order = NULL;

    FILE *f = fopen(ORDER_FILE, "r");
    if (f == NULL) {
        f = fopen(ORDER_FILE, "w");
        if (f == NULL) return 0;
        fprintf(f, "OrderID, OrderTime, CustomerName, CustomerEmail");
    }
    fclose(f);

    f = fopen(ORDER_FILE, "a");
    if (f == NULL) return 0;
    // Use PRIi64 to make it platform agnostic 
    fprintf(f, "\n%d, %" PRIi64 ", %s, %s", order.id, order.time, order.customer_name, order.customer_email);
    fclose(f);


    f = fopen(ORDER_ITEMS_FILE, "r");
    if (f == NULL) {
        f = fopen(ORDER_ITEMS_FILE, "w");
        if (f == NULL) return 0;
        fprintf(f, "OrderID, ProductID, Quantity, ItemPrice");
    }
    fclose(f);

    f = fopen(ORDER_ITEMS_FILE, "a");
    if (f == NULL) return 0;

    for (int i = 0; i < order.num_items; i++) {
        struct OrderItem *item = &(order.items[i]);
        fprintf(f, "\n%d, %d, %d, %d", order.id, item->id, item->quantity, item->price);

        struct Product *p = get_product_by_id(item->id);
        p->stock -= item->quantity;
    }

    fclose(f);
    return 1;
}

int calculate_revenue(time_t start, time_t end) {
    int total_revenue = 0;

    for (int i = 0; i < num_orders; i++) {
        struct Order *o = &(orders[i]);
        if (o->time < start || o->time > end) continue;

        for (int j = 0; j < o->num_items; j++) {
            struct OrderItem *item = &(o->items[j]);
            total_revenue += item->price * item->quantity;
        }
    }

    return total_revenue;
}
