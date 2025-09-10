#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "util.h"
#include "inventory.h"

struct Product *products = NULL;
int num_products = 0;
int products_capacity = 0;

void reset_product_data() {
    if (products) {
        for (int i = 0; i < num_products; i++) {
            free(products[i].name);
        }
        free(products);
        products = NULL;
        num_products = 0;
        products_capacity = 0;
    }
}

void sort_product_data() {
    for (int i = 0; i < num_products; i++) {
        int swapped = 0;
        for (int j = 0; j < num_products - i - 1; j++) {
            if (products[j].id > products[j+1].id) {
                struct Product tmp = products[j];
                products[j] = products[j+1];
                products[j+1] = tmp;
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

int search_product_id(int id) {
    int lb = 0;
    int ub = num_products - 1;

    while (lb <= ub) {
        int i = (lb + ub) / 2;

        if (products[i].id == id) {
            return i;
        } else if (products[i].id > id) {
            ub = i-1;
        } else {
            lb = i+1;
        }
    }

    return -1;
}

int load_inv_data() {
    FILE *f = fopen(INVENTORY_FILE, "r");
    if (f == NULL) {
        printf("Warning: File '%s' does not exist\n", INVENTORY_FILE);
        return 1;
    }

    reset_product_data();

    int lines = count_lines(f) - 1;
    products_capacity = lines;
    products = malloc(products_capacity * sizeof(struct Product));

    const char header[] = "ProductID, ProductName, Price, Stock";
    char buf[sizeof(header)+1] = {0};
    fgets(buf, sizeof(header)+1, f);
    if (buf[sizeof(header)-1] == '\n') buf[sizeof(header)-1] = '\0';
    if (strcmp(header, buf) != 0) {
        fprintf(stderr, "Invalid header in file '%s'. Expected '%s'.\n", INVENTORY_FILE, header);
        fclose(f);
        return 0;
    }

    for (int i = 0; i < lines; i++) {
        int id;
        int res = read_fmt(f, "%d", &id, 1);
        if (res == -1) break; // EOF
        if (res == 0 || !find_next_comma(f)) {
            fprintf(stderr, "Invalid data for product %d.\n", num_products + 1);
            fclose(f);
            return 0;
        }
        
        char *name = read_string(f);
        if (!find_next_comma(f)) {
            fprintf(stderr, "Invalid data for product %d.\n", num_products + 1);
            fclose(f);
            return 0;
        }

        int price;
        if (!read_fmt(f, "%d", &price, 0) || !find_next_comma(f)) {
            fprintf(stderr, "Invalid data for product %d.\n", num_products + 1);
            fclose(f);
            return 0;
        }

        int stock;
        if (!read_fmt(f, "%d", &stock, 0) || !end_of_line(f)) {
            fprintf(stderr, "Invalid data for product %d.\n", num_products + 1);
            fclose(f);
            return 0;
        }

        struct Product p = {id, name, price, stock};
        products[num_products++] = p;
    }

    fclose(f);
    sort_product_data();
    return 1;
}

int save_inv_data() {
    FILE *f = fopen(INVENTORY_FILE, "w");
    if (f == NULL) {
        fprintf(stderr, "CRITICAL ERROR: Failed to write inventory data! Dumping to stdout...\n\n");
        f = stdout;
    }

    fprintf(f, "ProductID, ProductName, Price, Stock");
    for (int i = 0; i < num_products; i++) {
        struct Product p = products[i];
        fprintf(f, "\n%d, %s, %d, %d", p.id, p.name, p.price, p.stock);
    }

    if (f != stdout) {
        fclose(f);
        return 0;
    }
    return 1;
}

struct Product *get_products(int *n) {
    if (n != NULL) *n = num_products;
    return products;
}

struct Product *get_product_by_id(int id) {
    int i = search_product_id(id);
    if (i == -1) return NULL;
    return &(products[i]);
}

int add_product(struct Product product) {
    if (num_products == products_capacity) {
        products_capacity += 10;
        products = realloc(products, products_capacity * sizeof(struct Product));
    }

    int lb = 0;
    int ub = num_products - 1;

    while (lb <= ub) {
        int i = (lb + ub) / 2;

        if (products[i].id == product.id) {
            return 0;
        } else if (products[i].id > product.id) {
            ub = i - 1;
        } else {
            lb = i + 1;
        }
    }

    for (int i = num_products; i > lb; i--) {
        products[i] = products[i - 1];
    }
    products[lb] = product;
    num_products++;

    return 1;
}
