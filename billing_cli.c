#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <limits.h>
#include "inventory.h"
#include "order.h"
#include "util.h"
#include "interface.h"

void start_new_order() {
    printf("\n");

    int id = start_order();
    printf("Order #%d", id);

    while (1) {
        printf("\n");
        struct Product *p;
        while ((p = input_product()) == NULL) {
            printf("Product does not exist.\n");

            if (!input_y_n("Enter again[y/n]? ")) {
                printf("Order cancelled.\n\n");
                return;
            }
        }

        int cancel = 0;
        int quantity;
        while (1) {
            quantity = input_int_range("Enter quantity: ", 1, INT_MAX);
            if (p->stock >= quantity) break;
    
            printf("Insufficient stock(%d) for the desired quantity(%d)\n", p->stock, quantity);
            printf("Choose an option:\n");
            printf("1. Remove product '%s' from order\n", p->name);
            printf("2. Update stock\n");
            printf("3. Cancel order\n");
    
            int choice = input_int_range("Choice: ", 1, 3);
            if (choice == 1) {
                cancel = 1;
                break;
            } else if (choice == 3) {
                printf("Order cancelled.\n\n");
                return;
            }

            int stock = input_int_range("Enter new stock: ", 0, INT_MAX);
            p->stock = stock;
            printf("Stock updated.\n");

            if (stock >= quantity) break;
            printf("New stock insufficient. Removing item.\n");
            cancel = 1;
            break;
        }
        if (cancel) continue;

        if (!add_item(p->id, quantity)) {
            printf("Failed to add item\n");
            continue;
        }

        printf("Added %d x %s\n", quantity, p->name);
        if (!input_y_n("Add more items[y/n]? ")) break;
    }

    int total = summarize_order(stdout);
    if (total == -1) {
        fprintf(stderr, "An error occurred\n");
        return;
    }

    if (input_y_n("Amount paid [y/n]? ")) {
        printf("Customer Name: ");
        char *name = malloc(256);
        input_str(name, 256);

        printf("Customer Email: ");
        char *email = malloc(256);
        input_str(email, 256);

        if (!complete_order(name, email)) {
            fprintf(stderr, "Could not complete order.\n");
        } else {
            printf("\nOrder Complete.\n");
        }
    } else {
        printf("Order cancelled.\n");
    }

    printf("\n");
}

void show_history() {
    int n;
    struct Order *orders = get_billing_history(&n);

    printf("\n\nOrder History\n");
    for (int i = 0; i < n; i++) {
        struct Order order = orders[i];

        printf("Order #%d\n", order.id);

        struct tm *dt = localtime(&order.time);
        printf("Date: %02d/%02d/%d\n", dt->tm_mday, dt->tm_mon + 1, dt->tm_year + 1900);
        printf("Time: %02d:%02d:%02d\n", dt->tm_hour, dt->tm_min, dt->tm_sec);

        printf("Customer Name: %s\n", order.customer_name);
        printf("Customer Email: %s\n", order.customer_email);

        printf("Items:\n");
        for (int j = 0; j < order.num_items; j++) {
            struct OrderItem item = order.items[j];
            struct Product *p = get_product_by_id(item.id);
            char *item_name = p == NULL ? "Unknown" : p->name;
            printf("  - [ID %d] %s (%d INR) x %d\n", item.id, item_name, item.price, item.quantity);
        }
        if (order.num_items == 0) printf("  None\n");

        printf("\n");
    }

    printf("\n");
}

void show_revenue() {
    printf("\n");
    time_t start_date = input_date("Enter start date: ");
    time_t end_date = input_date("Enter end date: ") + 86400; // Add one day to end_date
    int total_revenue = calculate_revenue(start_date, end_date);
    printf("Total revenue in the given period is %d INR.\n\n", total_revenue);
}

void show_todays_revenue() {
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);         
    tm.tm_hour = 0;
    tm.tm_min = 0;
    tm.tm_sec = 0;
    time_t start_time = mktime(&tm);
    printf("\nToday's revenue: %d INR\n\n", calculate_revenue(start_time, start_time + 86400));
}

void start_billing() {
    printf("\n");

    if (!load_billing_history()) {
        fprintf(stderr, "Failed to load order history!");
    }

    int updated = 0;

    int choice = -1;
    while (choice != 5) {
        printf("Choose an option:\n");
        printf("1. Start new order\n");
        printf("2. View order history\n");
        printf("3. Calculate revenue in a time period\n");
        printf("4. Show today's revenue\n");
        printf("5. Return to main menu\n");
        choice = input_int_range("Choice: ", 1, 5);

        if (choice == 1) {
            updated = 1;
            start_new_order();
        } else if (choice == 2) {
            show_history();
        } else if (choice == 3) {
            show_revenue();
        } else if (choice == 4) {
           show_todays_revenue();
        }
    }

    if (updated) save_inv_data();

    printf("\n");
}
