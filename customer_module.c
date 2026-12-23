/*
 * Mediport - Customer module
 * Responsible member: Member 1
 */
#include "customer.h"
#include "features.h"
#include "md5.h"
#include <time.h>



static int passwordMatchCustomer(const char *stored,const char *plain){char h[33];if(strlen(stored)==32){md5HashPassword(plain,h);return strcmp(stored,h)==0;}return strcmp(stored,plain)==0;}

void registerCustomer(void) {
    Customer c;
    printHeader("CUSTOMER REGISTRATION");

    if (customerCount >= MAX_CUSTOMERS) {
        printf("Customer limit reached.\n");
        pauseScreen();
        return;
    }

    readLine("Create username: ", c.username, sizeof(c.username));
    if (!c.username[0] || strchr(c.username, '|')) {
        printf("Invalid username.\n");
        pauseScreen();
        return;
    }
    if (usernameExists(c.username, 0)) {
        printf("This username is already registered.\n");
        pauseScreen();
        return;
    }

    readLine("Email address: ", c.email, sizeof(c.email));
    {
        char plain[TEXT];
        readLine("Create password: ", plain, sizeof(plain));
        readLine("Create password hint: ", c.hint, sizeof(c.hint));
        if (!plain[0] || !c.email[0] || !c.hint[0] || strchr(plain, '|') ||
            strchr(c.email, '|') || strchr(c.hint, '|')) {
            printf("All fields are required. Do not use the | character.\n");
            pauseScreen();
            return;
        }
        md5HashPassword(plain, c.password);
    }

    if (!c.email[0] || !c.password[0] || !c.hint[0] ||
        strchr(c.email, '|') || strchr(c.hint, '|')) {
        printf("All fields are required. Do not use the | character.\n");
        pauseScreen();
        return;
    }

    customers[customerCount++] = c;
    saveCustomers();
    printf("\nCustomer registration successful!\n");
    pauseScreen();
}

void customerLogin(void) {
    char user[TEXT], pass[TEXT];
    int i;

    printHeader("CUSTOMER LOGIN");
    readLine("Username: ", user, sizeof(user));
    readLine("Password: ", pass, sizeof(pass));

    for (i = 0; i < customerCount; i++) {
        if (equalsIgnoreCase(customers[i].username, user) &&
            passwordMatchCustomer(customers[i].password, pass)) {
            if(strlen(customers[i].password)!=32){ md5HashPassword(pass, customers[i].password); saveCustomers(); }
            strcpy(currentCustomer, customers[i].username);
            clearCart();
            printf("\nLogin successful. Welcome, %s!\n", currentCustomer);
            pauseScreen();
            customerMenu();
            return;
        }
    }
    printf("\nInvalid username or password.\n");
    pauseScreen();
}

void searchPharmacyByLocation(void) {
    int choice, ownerIndex, matches[MAX_OWNERS];
    int count = 0, i;

    printHeader("SEARCH PHARMACY BY LOCATION");
    selectLocation();

    for (i = 0; i < ownerCount; i++) {
        if (equalsIgnoreCase(owners[i].location, getSelectedLocation()) && ownerAccountApproved(owners[i].username))
            matches[count++] = i;
    }

    if (count == 0) {
        printf("\nNo pharmacy is available in %s yet. Try another location.\n",
               getSelectedLocation());
        pauseScreen();
        return;
    }

    printf("\nPHARMACIES IN %s\n", getSelectedLocation());
    printLine();
    printf("%-8s %-28s %-20s\n", "Choice", "Pharmacy", "Location");
    printLine();
    for (i = 0; i < count; i++) {
        ownerIndex = matches[i];
        printf("%-8d %-28s %-20s\n", i + 1,
               owners[ownerIndex].pharmacyName, owners[ownerIndex].location);
    }
    printLine();
    choice = readInt("Select pharmacy (0 to go back): ", 0, count);
    if (choice == 0) return;
    ownerIndex = matches[choice - 1];
    searchProductsInPharmacy(ownerIndex);
}

void searchProductsInPharmacy(int ownerIndex) {
    char keyword[TEXT];
    int i, found = 0;

    printHeader("SEARCH MEDICINE IN SELECTED PHARMACY");
    printf("Pharmacy : %s\nLocation : %s\n",
           owners[ownerIndex].pharmacyName, owners[ownerIndex].location);
    readLine("\nEnter medicine/product name: ", keyword, sizeof(keyword));

    if (!keyword[0]) {
        printf("Search text cannot be empty.\n");
        pauseScreen();
        return;
    }

    printf("\nSEARCH RESULTS\n");
    printLine();
    printf("%-7s %-25s %-12s %-12s\n",
           "ID", "Medicine", "Price (Tk)", "Stock");
    printLine();

    for (i = 0; i < itemCount; i++) {
        if (inventory[i].active && inventory[i].quantity > 0 &&
            equalsIgnoreCase(inventory[i].ownerUsername,
                             owners[ownerIndex].username) &&
            containsIgnoreCase(inventory[i].itemName, keyword)) {
            printf("%-7d %-25s %-12.2f %-12d\n",
                   inventory[i].id, inventory[i].itemName,
                   inventory[i].price, inventory[i].quantity);
            found = 1;
        }
    }

    printLine();
    if (!found) {
        printf("NOT AVAILABLE: This medicine is not available in %s.\n",
               owners[ownerIndex].pharmacyName);
        pauseScreen();
        return;
    }

    printf("\nADD TO CART\n");
    printf("Enter medicine ID: 1, 2, 3 ... (ID: 00 to exit)\n");
    addToCartFromSearch(ownerIndex);
}

void searchMedicineDirectly(void) {
    char keyword[TEXT];
    int i, found, id, idx, qty, existingQty, j;

    while (1) {
        printHeader("DIRECT MEDICINE SEARCH");
        readLine("Enter medicine name (0 to go back): ", keyword, sizeof(keyword));
        if (strcmp(keyword, "0") == 0) return;
        if (!keyword[0]) {
            printf("Please enter a medicine name.\n");
            pauseScreen();
            continue;
        }

        found = 0;
        printf("\nMEDICINE SEARCH RESULTS\n");
        printLine();
        printf("%-6s %-22s %-11s %-8s %-23s %-16s\n",
               "ID", "Medicine", "Price", "Stock", "Pharmacy", "Location");
        printLine();
        for (i = 0; i < itemCount; i++) {
            if (inventory[i].active && inventory[i].quantity > 0 &&
                findOwnerByUsername(inventory[i].ownerUsername) >= 0 &&
                ownerAccountApproved(inventory[i].ownerUsername) &&
                containsIgnoreCase(inventory[i].itemName, keyword)) {
                printf("%-6d %-22s %-11.2f %-8d %-23s %-16s\n",
                       inventory[i].id, inventory[i].itemName, inventory[i].price,
                       inventory[i].quantity, inventory[i].pharmacyName,
                       inventory[i].location);
                found = 1;
            }
        }
        printLine();
        if (!found) {
            printf("NOT AVAILABLE: No pharmacy currently has this medicine in stock.\n");
            pauseScreen();
            continue;
        }

        while (1) {
            id = readInt("Enter medicine ID to add (0 to finish): ", 0, 1000000);
            if (id == 0) break;
            idx = findItemById(id);
            if (idx < 0 || findOwnerByUsername(inventory[idx].ownerUsername) < 0 ||
                !ownerAccountApproved(inventory[idx].ownerUsername) ||
                !containsIgnoreCase(inventory[idx].itemName, keyword) || inventory[idx].quantity <= 0) {
                printf("Invalid ID or medicine is out of stock.\n");
                continue;
            }
            if (cartCount > 0 &&
                !equalsIgnoreCase(cartOwner, inventory[idx].ownerUsername)) {
                printf("Your cart can contain items from one pharmacy at a time.\n");
                printf("Please checkout or clear your cart before choosing another pharmacy.\n");
                break;
            }
            existingQty = 0;
            for (j = 0; j < cartCount; j++)
                if (cart[j].itemId == id) existingQty += cart[j].quantity;
            if (existingQty >= inventory[idx].quantity) {
                printf("Available stock limit reached for this medicine.\n");
                continue;
            }
            if (cartCount >= MAX_CART) {
                printf("Cart is full.\n");
                break;
            }
            qty = readInt("Enter quantity: ", 1, inventory[idx].quantity - existingQty);
            for (j = 0; j < cartCount; j++)
                if (cart[j].itemId == id) break;
            if (j < cartCount) cart[j].quantity += qty;
            else {
                cart[cartCount].itemId = id;
                cart[cartCount].quantity = qty;
                cartCount++;
            }
            strcpy(cartOwner, inventory[idx].ownerUsername);
            printf("Added to cart: %s | %s | Qty: %d\n",
                   inventory[idx].itemName, inventory[idx].pharmacyName, qty);
            printf("Enter another medicine ID or 0 to finish.\n");
        }
        printHeader("CART UPDATED");
        viewCart();
        printf("\n1. Search another medicine\n0. Back to customer menu\n");
        if (readInt("Choose: ", 0, 1) == 0) return;
    }
}

typedef struct { int itemIndex, left, right; } MedicineBSTNode;
static int compareMedicineName(const char *a, const char *b) {
    while (*a && *b) { int x=tolower((unsigned char)*a), y=tolower((unsigned char)*b); if(x<y)return -1;if(x>y)return 1;a++;b++; }
    if (*a) return 1;
    if (*b) return -1;
    return 0;
}
static void bstInsert(MedicineBSTNode nodes[], int *root, int nodeIndex) {
    int cur=*root;
    if(cur<0){*root=nodeIndex;return;}
    while(1){int cmp=compareMedicineName(inventory[nodes[nodeIndex].itemIndex].itemName,inventory[nodes[cur].itemIndex].itemName);if(cmp<0){if(nodes[cur].left<0){nodes[cur].left=nodeIndex;return;}cur=nodes[cur].left;}else{if(nodes[cur].right<0){nodes[cur].right=nodeIndex;return;}cur=nodes[cur].right;}}
}
void binaryTreeSearchMedicine(void) {
    MedicineBSTNode nodes[MAX_ITEMS]; int root=-1,n=0,i,cur,cmp,idx,qty; char key[TEXT];
    printHeader("BINARY SEARCH TREE MEDICINE SEARCH");
    for(i=0;i<itemCount;i++) if(inventory[i].active&&inventory[i].quantity>0){nodes[n].itemIndex=i;nodes[n].left=nodes[n].right=-1;bstInsert(nodes,&root,n);n++;}
    if(root<0){puts("No medicine is currently in stock.");pauseScreen();return;}
    readLine("Enter exact medicine name: ",key,sizeof(key));
    if(!key[0]){puts("Medicine name cannot be empty.");pauseScreen();return;}
    cur=root;idx=-1;
    while(cur>=0){cmp=compareMedicineName(key,inventory[nodes[cur].itemIndex].itemName);if(cmp==0){idx=nodes[cur].itemIndex;break;}cur=cmp<0?nodes[cur].left:nodes[cur].right;}
    if(idx<0){puts("Medicine not found in current stock.");pauseScreen();return;}
    printf("Medicine: %s\nPharmacy: %s\nLocation: %s\nPrice: Tk %.2f\nAvailable: %d\n",inventory[idx].itemName,inventory[idx].pharmacyName,inventory[idx].location,inventory[idx].price,inventory[idx].quantity);
    if(cartCount>0&&!equalsIgnoreCase(cartOwner,inventory[idx].ownerUsername)){puts("Your cart already contains items from another pharmacy. Checkout or clear it first.");pauseScreen();return;}
    qty=readInt("Quantity to add (0 cancel): ",0,inventory[idx].quantity);if(qty>0){int j;for(j=0;j<cartCount;j++)if(cart[j].itemId==inventory[idx].id)break;if(j<cartCount)cart[j].quantity+=qty;else if(cartCount<MAX_CART){cart[cartCount].itemId=inventory[idx].id;cart[cartCount].quantity=qty;cartCount++;}strcpy(cartOwner,inventory[idx].ownerUsername);puts("Medicine added to cart.");}pauseScreen();
}

void clearCart(void) {
    cartCount = 0;
    cartOwner[0] = '\0';
}

void addToCartFromSearch(int ownerIndex) {
    int id, idx, qty, i, existingQty;

    while (1) {
        id = readInt("Medicine ID (00 to exit): ", 0, 1000000);
        if (id == 0) break;

        idx = findItemById(id);
        if (idx < 0 ||
            !equalsIgnoreCase(inventory[idx].ownerUsername,
                              owners[ownerIndex].username)) {
            printf("This ID does not belong to the selected pharmacy.\n");
            continue;
        }

        if (inventory[idx].quantity <= 0) {
            printf("This medicine is out of stock.\n");
            continue;
        }

        if (cartCount > 0 &&
            !equalsIgnoreCase(cartOwner, inventory[idx].ownerUsername)) {
            printf("Your cart already contains items from another pharmacy.\n");
            printf("Please checkout or remove those items first.\n");
            break;
        }

        existingQty = 0;
        for (i = 0; i < cartCount; i++) {
            if (cart[i].itemId == id) existingQty += cart[i].quantity;
        }

        if (existingQty >= inventory[idx].quantity) {
            printf("No more stock is available for this medicine.\n");
            continue;
        }

        if (cartCount >= MAX_CART) {
            printf("Cart is full.\n");
            break;
        }

        qty = readInt("Quantity: ", 1, inventory[idx].quantity - existingQty);

        for (i = 0; i < cartCount; i++) {
            if (cart[i].itemId == id) break;
        }

        if (i < cartCount) {
            cart[i].quantity += qty;
        } else {
            cart[cartCount].itemId = id;
            cart[cartCount].quantity = qty;
            cartCount++;
        }

        strcpy(cartOwner, inventory[idx].ownerUsername);
        printf("Added: %s | Quantity: %d\n", inventory[idx].itemName, qty);
        printf("For more cart items, enter another ID. Enter ID: 00 to exit.\n");
    }

    if (cartCount > 0) {
        printf("\nYour cart has been updated.\n");
        viewCart();
        pauseScreen();
    }
}

void viewCart(void) {
    int i, idx;
    double total = 0;

    printLine();
    printf("YOUR CART\n");
    printLine();
    if (cartCount == 0) {
        printf("Your cart is empty.\n");
        return;
    }

    for (i = 0; i < cartCount; i++) {
        idx = findItemById(cart[i].itemId);
        if (idx >= 0) {
            double subtotal = inventory[idx].price * cart[i].quantity;
            printf("ID: %-5d Medicine: %-22s Qty: %-4d Unit: Tk %-8.2f Subtotal: Tk %.2f\n",
                   inventory[idx].id, inventory[idx].itemName,
                   cart[i].quantity, inventory[idx].price, subtotal);
            total += subtotal;
        }
    }
    printLine();
    printf("Medicine total: Tk %.2f\n", total);
    idx = findItemById(cart[0].itemId);
    if (idx >= 0) {
        printf("Pharmacy: %s\n", inventory[idx].pharmacyName);
        printf("Location: %s\n", inventory[idx].location);
    }
}

void removeFromCart(void) {
    int id, i, j, found;

    printHeader("DELETE CART ITEMS");
    if (cartCount == 0) {
        printf("Your cart is empty.\n");
        pauseScreen();
        return;
    }

    viewCart();
    printf("\nDelete cart ID: 1, 2, 3 ... (ID: 00 to exit)\n");

    while (cartCount > 0) {
        id = readInt("Cart medicine ID (00 to exit): ", 0, 1000000);
        if (id == 0) break;

        found = -1;
        for (i = 0; i < cartCount; i++) {
            if (cart[i].itemId == id) {
                found = i;
                break;
            }
        }

        if (found < 0) {
            printf("This ID is not in your cart. Try again.\n");
            continue;
        }

        for (j = found; j < cartCount - 1; j++)
            cart[j] = cart[j + 1];
        cartCount--;

        if (cartCount == 0) {
            cartOwner[0] = '\0';
            printf("Cart is now empty.\n");
            break;
        }

        printf("Cart item ID %d deleted successfully.\n", id);
        viewCart();
        printf("For more cart delete, enter another ID. Enter ID: 00 to exit.\n");
    }
    pauseScreen();
}

void checkout(void) {
    int i, deliveryId, paymentId;
    int orderId;
    double productsTotal = 0, deliveryCharge = 0, grandTotal;
    char payment[40], delivery[40];
    const char *deliveryNames[] = {"Cycle", "Bike", "Drone"};
    const double charges[] = {30.0, 50.0, 70.0};
    const int eta[] = {30, 20, 10};

    printHeader("CHECKOUT AND DELIVERY");
    if (cartCount == 0) {
        printf("Your cart is empty. Search and add a medicine first.\n");
        pauseScreen();
        return;
    }

    for (i = 0; i < cartCount; i++) {
        int idx = findItemById(cart[i].itemId);
        if (idx < 0 || inventory[idx].quantity < cart[i].quantity) {
            printf("Stock changed for a cart item. Please review your cart.\n");
            pauseScreen();
            return;
        }
        productsTotal += inventory[idx].price * cart[i].quantity;
    }

    printf("Pharmacy: %s\n", inventory[findItemById(cart[0].itemId)].pharmacyName);
    printf("Medicine total: Tk %.2f\n", productsTotal);

    printf("\nSelect delivery destination:\n");
    selectLocation();

    printf("\nSELECT DELIVERY METHOD (FIXED CHARGE)\n");
    printf("1. Cycle - Tk 30 - 30 minutes\n2. Bike - Tk 50 - 20 minutes\n3. Drone - Tk 70 - 10 minutes\n");
    deliveryId = readInt("Delivery ID: ", 1, 3) - 1;
    deliveryCharge = charges[deliveryId];

    printf("\nPAYMENT METHOD\n");
    printf("1. bKash (simulation)\n2. Nagad (simulation)\n");
    printf("3. Other mobile banking (simulation)\n4. Cash on delivery\n");
    paymentId = readInt("Payment ID: ", 1, 4);

    if (paymentId == 1) strcpy(payment, "bKash simulation");
    else if (paymentId == 2) strcpy(payment, "Nagad simulation");
    else if (paymentId == 3) strcpy(payment, "Other mobile banking simulation");
    else strcpy(payment, "Cash on delivery");

    strcpy(delivery, deliveryNames[deliveryId]);
    grandTotal = productsTotal + deliveryCharge;

    printLine();
    printf("FINAL BILL\n");
    printLine();
    printf("Customer          : %s\n", currentCustomer);
    printf("Pharmacy          : %s\n", inventory[findItemById(cart[0].itemId)].pharmacyName);
    printf("Delivery location : %s\n", getSelectedLocation());
    printf("Delivery method   : %s (%d minutes estimate)\n", delivery, eta[deliveryId]);
    printf("Medicine total    : Tk %.2f\n", productsTotal);
    printf("Delivery charge   : Tk %.2f\n", deliveryCharge);
    printf("-----------------------------------------------\n");
    printf("GRAND TOTAL       : Tk %.2f\n", grandTotal);
    printf("Payment           : %s\n", payment);
    printLine();

    printf("1. Confirm order\n0. Cancel order\n");
    if (readInt("Choose: ", 0, 1) == 0) {
        printf("Order cancelled. Your cart is unchanged.\n");
        pauseScreen();
        return;
    }

    orderId = 1;
    {
        FILE *fp = fopen(FILE_ORDERS, "r");
        char line[900];
        int savedId;
        if (fp) {
            while (fgets(line, sizeof(line), fp)) {
                if (sscanf(line, "Order=%d", &savedId) == 1 && savedId >= orderId)
                    orderId = savedId + 1;
            }
            fclose(fp);
        }
    }

    for (i = 0; i < cartCount; i++) {
        int idx = findItemById(cart[i].itemId);
        InventoryItem *it = &inventory[idx];
        double productTotal = it->price * cart[i].quantity;
        double thisDeliveryCharge = (i == 0 ? deliveryCharge : 0.0);

        it->quantity -= cart[i].quantity;
        appendOrderRecord(orderId, it->ownerUsername, it->pharmacyName,
                          it->location, currentCustomer, it->itemName,
                          cart[i].quantity, productTotal, thisDeliveryCharge,
                          grandTotal, payment, delivery, getSelectedLocation());
        recordTransaction("SALE", it->ownerUsername, it->itemName, cart[i].quantity, it->costPrice, it->price);
    }

    saveInventory();
    { char otp[7]; createDeliveryRequest(orderId,currentCustomer,inventory[findItemById(cart[0].itemId)].ownerUsername,delivery,otp); customerOrderOtpNotice(orderId,otp); printf("\nYOUR PRIVATE DELIVERY OTP: %s\n", otp); printf("Keep this OTP private. Share it only with your assigned rider when the order arrives. You can also find it in My Notifications.\n"); }
    printf("\nORDER PLACED SUCCESSFULLY!\n");
    printf("Order ID: %d\n", orderId);
    printf("Total paid/due: Tk %.2f\n", grandTotal);
    printf("This is a classroom simulation; no real payment or delivery occurs.\n");
    clearCart();
    pauseScreen();
}

void showCustomerOrders(void) {
    FILE *fp = fopen(FILE_ORDERS, "r");
    char line[900], key[TEXT + 20];
    int found = 0;

    printHeader("MY ORDER HISTORY");
    if (!fp) {
        printf("No order history found.\n");
        pauseScreen();
        return;
    }

    snprintf(key, sizeof(key), "Customer=%s |", currentCustomer);
    printLine();
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, key)) {
            printf("%s", line);
            found = 1;
        }
    }
    fclose(fp);

    if (!found) printf("You have not placed any orders yet.\n");
    else {
        FILE *df = fopen("mediport_deliveries.txt", "r");
        char dl[600], cu[TEXT], ow[TEXT], otp[TEXT], method[TEXT], status[TEXT], extra[TEXT];
        int id, any = 0;
        printf("\nDELIVERY TRACKING\n");
        if (df) {
            while (fgets(dl, sizeof(dl), df)) {
                if (sscanf(dl, "%d|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^\n]", &id, cu, ow, otp, method, status, extra) == 7 &&
                    equalsIgnoreCase(cu, currentCustomer)) {
                    printf("Order #%d | Status: %s", id,
                           !strcmp(status, "WAITING_OWNER") ? "Waiting for pharmacy" :
                           !strcmp(status, "AVAILABLE") ? "Waiting for rider" :
                           !strcmp(status, "DELIVERED") ? "Delivered" :
                           strncmp(status, "PICKED_UP_", 10) == 0 ? "Medicine picked up; on the way" : "Rider assigned");
                    if (strncmp(status, "PICKED_UP_", 10) == 0) printf(" | Rider: %s", status + 10);
                    else if (strcmp(status, "WAITING_OWNER") && strcmp(status, "AVAILABLE") && strcmp(status, "DELIVERED"))
                        printf(" | Rider: %s", status);
                    printf("\n"); any = 1;
                }
            }
            fclose(df);
        }
        if (!any) puts("No delivery tracking record found.");
    }
    pauseScreen();
}

void customerMenu(void) {
    int choice;

    while (1) {
        printHeader("CUSTOMER PANEL");
        printf("Logged in as: %s\n\n", currentCustomer);
        printf("1. Search pharmacy by location\n");
        printf("2. Direct search medicine\n");
        printf("3. View cart\n");
        printf("4. Delete cart item\n");
        printf("5. Checkout / Place order\n");
        printf("6. My order history\n");
        printf("7. Request unavailable medicine from a pharmacy\n");
        printf("8. My notifications\n");
        printf("9. Rate a delivered rider\n");
        printf("10. Exact medicine search (BST)\n");
        printf("11. My medicine request status\n");
        printf("12. Llama AI Assistant\n");
        printf("0. Logout\n");
        choice = readInt("\nEnter choice: ", 0, 12);

        switch (choice) {
            case 1: searchPharmacyByLocation(); break;
            case 2: searchMedicineDirectly(); break;
            case 3:
                printHeader("MY CART");
                viewCart();
                if (cartCount > 0) {
                    printf("\n1. Delete an item\n0. Back to customer menu\n");
                    if (readInt("Choose: ", 0, 1) == 1) removeFromCart();
                } else pauseScreen();
                break;
            case 4: removeFromCart(); break;
            case 5: checkout(); break;
            case 6: showCustomerOrders(); break;
            case 7: customerMedicineRequest(); break;
            case 8: customerNotifications(); break;
            case 9: customerRateRider(); break;
            case 10: binaryTreeSearchMedicine(); break;
            case 11: customerMyMedicineRequests(); break;
            case 12: aiAssistant(); break;
            case 0:
                clearCart();
                currentCustomer[0] = '\0';
                printf("Customer logged out successfully.\n");
                return;
        }
    }
}

void customerPanel(void) {
    int choice;
    while (1) {
        printHeader("CUSTOMER ACCESS");
        printf("1. Customer Registration\n");
        printf("2. Customer Login\n");
        printf("3. Forgot Customer Password\n");
        printf("0. Back to main page\n");
        choice = readInt("\nEnter choice: ", 0, 3);

        switch (choice) {
            case 1: registerCustomer(); break;
            case 2: customerLogin(); break;
            case 3:
                printHeader("CUSTOMER PASSWORD RECOVERY");
                {
                    char user[TEXT], hint[TEXT];
                    int i, found = 0;
                    readLine("Username: ", user, sizeof(user));
                    readLine("Password hint: ", hint, sizeof(hint));
                    for (i = 0; i < customerCount; i++) {
                        if (equalsIgnoreCase(customers[i].username, user)) {
                            found = 1;
                            if (strcmp(customers[i].hint, hint) == 0) {
                                char np[TEXT];
                                readLine("Create new password: ", np, sizeof(np));
                                if (!np[0] || strchr(np, '|')) printf("New password cannot be empty or contain |.\n");
                                else { md5HashPassword(np, customers[i].password); saveCustomers(); printf("Password reset successful.\n"); }
                            } else printf("Password hint did not match.\n");
                            break;
                        }
                    }
                    if (!found) printf("Customer account not found.\n");
                    pauseScreen();
                }
                break;
            case 0: return;
        }
    }
}

#define REQUEST_FILE "mediport_medicine_requests.txt"
#define NOTICE_FILE "mediport_notifications.txt"
#define DELIVERY_FILE "mediport_deliveries.txt"
static int nextRequestId=1;
static void notifyUser(const char *user,const char *message) { FILE *f=fopen(NOTICE_FILE,"a"); if(f){fprintf(f,"%s|%s|0\n",user,message);fclose(f);} }

void customerOrderOtpNotice(int orderId,const char *otp){char msg[180];snprintf(msg,sizeof(msg),"Order #%d delivery OTP: %s. Share it only with your assigned rider when your order arrives.",orderId,otp);notifyUser(currentCustomer,msg);}
void customerNotifications(void){FILE*f=fopen(NOTICE_FILE,"r");char line[500],u[TEXT],msg[350],readFlag[8];int found=0;printHeader("MY NOTIFICATIONS");if(!f){puts("No notifications yet.");pauseScreen();return;}while(fgets(line,sizeof(line),f)){if(sscanf(line,"%99[^|]|%349[^|]|%7[^\n]",u,msg,readFlag)==3&&equalsIgnoreCase(u,currentCustomer)){printf("%s\n",msg);found=1;}}fclose(f);if(!found)puts("No notifications yet.");pauseScreen();}
void customerMedicineRequest(void){int i,arr[MAX_OWNERS],n=0,ch,qty;char med[TEXT],line[500];FILE*f;printHeader("REQUEST MEDICINE FROM A PHARMACY");selectLocation();for(i=0;i<ownerCount;i++)if(equalsIgnoreCase(owners[i].location,getSelectedLocation()) && ownerAccountApproved(owners[i].username))arr[n++]=i;if(!n){puts("No pharmacy in this location.");pauseScreen();return;}for(i=0;i<n;i++)printf("%d. %s\n",i+1,owners[arr[i]].pharmacyName);ch=readInt("Select exact pharmacy: ",1,n);readLine("Medicine name: ",med,sizeof(med));if(!med[0]||strchr(med,'|')){puts("Invalid medicine name.");pauseScreen();return;}qty=readInt("Requested quantity: ",1,10000);for(i=0;i<itemCount;i++)if(inventory[i].active&&equalsIgnoreCase(inventory[i].ownerUsername,owners[arr[ch-1]].username)&&equalsIgnoreCase(inventory[i].itemName,med)&&inventory[i].quantity>0){puts("This medicine is already available at the selected pharmacy. You can order it directly.");pauseScreen();return;}f=fopen(REQUEST_FILE,"a+");if(!f){puts("Could not save request.");pauseScreen();return;}rewind(f);while(fgets(line,sizeof(line),f)){int id;if(sscanf(line,"%d|",&id)==1&&id>=nextRequestId)nextRequestId=id+1;}fprintf(f,"%d|%s|%s|%s|%d|PENDING\n",nextRequestId,currentCustomer,owners[arr[ch-1]].username,med,qty);fclose(f);printf("Request #%d sent to %s.\n",nextRequestId,owners[arr[ch-1]].pharmacyName);{char msg[220];snprintf(msg,sizeof(msg),"New medicine request #%d: %s (quantity %d).",nextRequestId,med,qty);notifyUser(owners[arr[ch-1]].username,msg);}pauseScreen();}

void customerMyMedicineRequests(void) {
    FILE *f = fopen(REQUEST_FILE, "r"); char line[500], customer[TEXT], owner[TEXT], medicine[TEXT], status[24];
    int id, qty, found = 0; printHeader("MY MEDICINE REQUESTS");
    if (!f) { puts("You have not requested any medicine yet."); pauseScreen(); return; }
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "%d|%99[^|]|%99[^|]|%99[^|]|%d|%23[^\n]", &id, customer, owner, medicine, &qty, status) == 6 && equalsIgnoreCase(customer, currentCustomer)) {
            int oi = findOwnerByUsername(owner);
            printf("Request #%d | %s | Qty: %d | Pharmacy: %s | Status: %s\n", id, medicine, qty, oi >= 0 ? owners[oi].pharmacyName : owner, status);
            found = 1;
        }
    }
    fclose(f); if (!found) puts("You have not requested any medicine yet."); pauseScreen();
}

void customerRateRider(void) {
    FILE *f = fopen(DELIVERY_FILE, "r");
    char line[500], cu[TEXT], ow[TEXT], otp[TEXT], method[TEXT], status[TEXT], rider[TEXT];
    int id, orderId, found = 0, rating;
    char comment[TEXT];
    if (!f) { puts("No delivered orders to rate."); pauseScreen(); return; }
    puts("Your delivered orders:");
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "%d|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^\n]", &id, cu, ow, otp, method, status, rider) == 7 &&
            equalsIgnoreCase(cu, currentCustomer) && !strcmp(status, "DELIVERED")) {
            printf("Order #%d | Rider: %s\n", id, rider); found = 1;
        }
    }
    fclose(f);
    if (!found) { puts("No delivered orders available for rating."); pauseScreen(); return; }
    orderId = readInt("Order ID to rate (0 back): ", 0, 10000000);
    if (!orderId) return;
    f = fopen(DELIVERY_FILE, "r"); found = 0;
    if (f) {
        while (fgets(line, sizeof(line), f)) {
            if (sscanf(line, "%d|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^\n]", &id, cu, ow, otp, method, status, rider) == 7 &&
                id == orderId && equalsIgnoreCase(cu, currentCustomer) && !strcmp(status, "DELIVERED")) { found = 1; break; }
        }
        fclose(f);
    }
    if (!found) { puts("Delivered order not found for your account."); pauseScreen(); return; }
    rating = readInt("Rate rider (1-5): ", 1, 5);
    readLine("Short feedback: ", comment, sizeof(comment));
    f = fopen("mediport_rider_feedback.txt", "a");
    if (f) { fprintf(f, "%s|%s|%d|%d|%.90s\n", rider, currentCustomer, orderId, rating, comment); fclose(f); puts("Thank you. Your rating has been saved."); }
    else puts("Could not save feedback.");
    pauseScreen();
}
