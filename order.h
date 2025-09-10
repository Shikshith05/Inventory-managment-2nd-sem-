#pragma once
#include <time.h>
#include <stdio.h>

#define ORDER_FILE "orders.csv"
#define ORDER_ITEMS_FILE "order_items.csv"

struct OrderItem {
    int id; // Product ID
    int quantity;
    int price;
};

struct Order {
    int id;
    struct OrderItem *items;
    int num_items;
    time_t time;
    char *customer_name;
    char *customer_email;
};

// Free and reset billing data
void reset_order_data();

// Load billing history from disk.
// Returns 1 for success, 0 for failure.
int load_billing_history();

// Returns array of Order structs and sets n to length.
struct Order *get_billing_history(int *n);

// Returns the order if the id is valid, otherwise returns NULL.
struct Order *get_order_by_id(int id);

// Returns the order ID.
int start_order();

// Add an item to an ongoing order via its ID.
// Returns 1 for success, 0 for failure.
int add_item(int item_id, int quantity);

// Displays the order summary and returns the total bill for the ongoing order or -1 for error.
int summarize_order(FILE *f);

// Mark the order as complete and update records.
// Returns 1 for success, 0 for failure.
int complete_order(char *customer_name, char *customer_email);

// Calculate revenue for a given time period.
int calculate_revenue(time_t start, time_t end);
