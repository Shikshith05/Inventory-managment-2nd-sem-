#include <stdio.h>
#include "inventory.h"
#include "order.h"
#include "interface.h"
#include "util.h"

int main() {
    printf("InventoryManager\n\n");

    if (!load_inv_data()) {
        fprintf(stderr, "Failed to load inventory data.");
        return 1;
    }

    int choice = -1;
    while (choice != 3) {
        printf("Choose an option:\n");
        printf("1. Manage Inventory\n");
        printf("2. Billing\n");
        printf("3. Exit\n");
        choice = input_int_range("Choice: ", 1, 3);

        if (choice == 1) {
            start_inv_manager();
        } else if (choice == 2) {
            start_billing();
        }
    }

    int result = save_inv_data();
    reset_product_data();
    reset_order_data();
    return result;
}
