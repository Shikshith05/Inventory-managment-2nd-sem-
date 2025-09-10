#pragma once

#define INVENTORY_FILE "inventory.csv"

struct Product {
    int id;
    char *name;
    int price;
    int stock;
};

// Free and reset all inventory data
void reset_product_data();

// Load inventory data from disk.
// Returns 1 for success, 0 for failure.
int load_inv_data();

// Write inventory data to disk.
// Returns 1 for success, 0 for failure.
int save_inv_data();

// Returns array of products and sets n to length
struct Product *get_products(int *n);

// Returns NULL if ID is invalid
struct Product *get_product_by_id(int id);

// Returns 1 for success, 0 if product ID is not unique
int add_product(struct Product product);
