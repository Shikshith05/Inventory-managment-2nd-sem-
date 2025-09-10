#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "util.h"
#include "inventory.h"
#include "interface.h"

void view_inv() {
    printf("\n\n======== Inventory ========\n\n");

    int n;
    struct Product *products = get_products(&n);

    for (int i = 0; i < n; i++) {
        struct Product p = products[i];
        printf("ID %d: %s - %d INR - %d in stock\n", p.id, p.name, p.price, p.stock);
    }

    printf("\n===========================\n\n");
}

void view_low_stock() {
    int filter = input_int_range("Enter filter amount(max stock to display): ", 1, INT_MAX);

    printf("Products with less than %d stock:\n", filter);
    int n;
    struct Product *products = get_products(&n);
    for (int i = 0; i < n; i++) {
        struct Product p = products[i];
        if (p.stock < filter) {
            printf("(ID %d) %s - %d in stock\n", p.id, p.name, p.stock);
        }
    }

    printf("\n");
}

void update_stock() {
    printf("\n");

    struct Product *p;
    if ((p = input_product()) == NULL) {
        printf("Product does not exist.\n\n");
        return;
    }

    printf("Product: %s\nStock: %d\n\n", p->name, p->stock);
    int stock = input_int_range("Enter new stock: ", 0, INT_MAX);
    p->stock = stock;
    printf("Stock updated.\n\n");
}

void update_price() {
    printf("\n");

    struct Product *p;
    if ((p = input_product()) == NULL) {
        printf("Product does not exist.\n\n");
        return;
    }

    printf("Product: %s\nPrice: %d INR\n\n", p->name, p->price);
    int price = input_int_range("Enter new price: ", 0, INT_MAX);

    p->price = price;
    printf("Price updated.\n\n");
}

void view_product() {
    printf("\n");

    struct Product *p;
    if ((p = input_product()) == NULL) {
        printf("Product does not exist.\n\n");
        return;
    }

    printf("\n%s\nID: %d\nPrice: %d INR\nStock: %d\n\n", p->name, p->id, p->price, p->stock);
}

void add_new_product() {
    printf("\n");

    int id;
    while (1) {
        id = input_int("Enter new product ID: ");

        struct Product *p;
        if ((p = get_product_by_id(id)) == NULL) break;
        printf("ID %d is already in use by '%s'\n", id, p->name);
    }

    char *name = malloc(256);
    while (1) {
        printf("Enter new product name: ");
        input_str(name, 256);

        if (strchr(name, ',') == NULL) break;
        printf("Name cannot contain ','\n");
    }

    int price = input_int_range("Enter new product price: ", 0, INT_MAX);
    int stock = input_int_range("Enter new product stock: ", 0, INT_MAX);

    struct Product p = {id, name, price, stock};
    if (add_product(p)) printf("Product added.\n\n");
    else printf("Could not add product.\n");
}

void start_inv_manager() {
    printf("\n");

    int updated = 0;

    int choice = -1;
    while (choice != 7) {
        printf("Choose an option:\n");
        printf("1. View inventory\n");
        printf("2. View products with low stock\n");
        printf("3. Update product stock\n");
        printf("4. Update product price\n");
        printf("5. Get product details\n");
        printf("6. Add a new product\n");
        printf("7. Return to main menu\n");
        choice = input_int_range("Choice: ", 1, 7);

        if (choice == 1) {
            view_inv();
        } else if (choice == 2) {
            view_low_stock();
        } else if (choice == 3) {
            updated = 1;
            update_stock();
        } else if (choice == 4) {
            updated = 1;
            update_price();
        } else if (choice == 5) {
            view_product();
        } else if (choice == 6) {
            updated = 1;
            add_new_product();
        }
    }

    if (updated) save_inv_data();

    printf("\n");
}
