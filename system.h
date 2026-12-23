#ifndef MEDIPORT_SYSTEM_H
#define MEDIPORT_SYSTEM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_CUSTOMERS 200
#define MAX_OWNERS 100
#define MAX_ITEMS 2000
#define MAX_CART 50
#define TEXT 100

#define FILE_CUSTOMERS "mediport_customers.txt"
#define FILE_OWNERS    "mediport_owners.txt"
#define FILE_ITEMS     "mediport_inventory.txt"
#define FILE_ORDERS    "mediport_demo_orders.txt"
#define LOCATION_COUNT 15

typedef struct {
    char username[TEXT];
    char email[TEXT];
    char password[TEXT];
    char hint[TEXT];
} Customer;

typedef struct {
    char username[TEXT];
    char pharmacyName[TEXT];
    char location[TEXT];
    char password[TEXT];
    char hint[TEXT];
} Owner;

typedef struct {
    int id;
    char ownerUsername[TEXT];
    char pharmacyName[TEXT];
    char location[TEXT];
    char itemName[TEXT];
    double price;
    double costPrice;
    int quantity;
    int active;
} InventoryItem;

typedef struct {
    int itemId;
    int quantity;
} CartLine;

/* Shared data: defined once in system.c */
extern Customer customers[MAX_CUSTOMERS];
extern Owner owners[MAX_OWNERS];
extern InventoryItem inventory[MAX_ITEMS];
extern CartLine cart[MAX_CART];

extern int customerCount;
extern int ownerCount;
extern int itemCount;
extern int cartCount;
extern int nextItemId;
extern int inputClosed;

extern char currentCustomer[TEXT];
extern char cartOwner[TEXT];
extern char selectedLocationName[TEXT];

extern const char *locations[];
extern const int locationIds[];

/* Shared/system functions */
void clearScreen(void);
void printLine(void);
void printHeader(const char *title);
void trim(char *s);
void readLine(const char *prompt, char *out, size_t size);
int readInt(const char *prompt, int min, int max);
double readDouble(const char *prompt, double min, double max);
void pauseScreen(void);
int equalsIgnoreCase(const char *a, const char *b);
int containsIgnoreCase(const char *text, const char *part);
void showLocations(void);
int selectLocation(void);
const char *getSelectedLocation(void);
void showDefaultPharmacies(void);
void showAllPharmaciesAtLocation(int locationIndex);
int usernameExists(const char *username, int ownerAccount);
int findOwnerByUsername(const char *username);
int findItemById(int id);
void saveCustomers(void);
void saveOwners(void);
void saveInventory(void);
void loadData(void);
void ensureDefaultPharmacies(void);
void appendOrderRecord(int orderId, const char *owner, const char *pharmacy, const char *location, const char *customer, const char *product, int qty, double productTotal, double deliveryCharge, double grandTotal, const char *payment, const char *delivery, const char *destination);
void mainMenu(void);
int ownerAccountApproved(const char *username);

#endif /* MEDIPORT_SYSTEM_H */
