/*
 * Mediport - System and shared module
 * Responsible member: Member 3
 */
#include "system.h"
#include "customer.h"
#include "pharmacy.h"
#include "features.h"
#include "md5.h"
#ifdef _WIN32
#include <windows.h>
/* Restore Mediport buffer-size macro after Windows headers redefine TEXT. */
#ifdef TEXT
#undef TEXT
#endif
#define TEXT 100
#endif

/* Shared global data: one definition for the whole program */
Customer customers[MAX_CUSTOMERS];
Owner owners[MAX_OWNERS];
InventoryItem inventory[MAX_ITEMS];
CartLine cart[MAX_CART];

int customerCount = 0;
int ownerCount = 0;
int itemCount = 0;
int cartCount = 0;
int nextItemId = 1;
int inputClosed = 0;

char currentCustomer[TEXT] = "";
char cartOwner[TEXT] = "";
char selectedLocationName[TEXT] = "";

const char *locations[] = {
    "Dattapara", "Baro Bazar", "Changoan", "Khagan", "Charabag",
    "Akran", "Tork Fashion", "YKSG-1", "YKSG-2", "YKSG-3",
    "Savar", "RASG-1", "RASG-2", "RASG-3", "Kumkumari"
};

const int locationIds[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};





void clearScreen(void) {
#ifdef _WIN32
    system("cls");
#else
    printf("\033[2J\033[H");
#endif
}

void printLine(void) {
    printf("====================================================================\n");
}

void printHeader(const char *title) {
    clearScreen();
#ifdef _WIN32
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_INTENSITY);
#else
    printf("\033[1;36m");
#endif
    printLine();
    printf("                 MEDIPORT\n");
    printf("                 %s\n", title);
    printLine();
#ifdef _WIN32
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
#else
    printf("\033[0m");
#endif
}

void trim(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r' ||
                     isspace((unsigned char)s[n - 1]))) {
        s[--n] = '\0';
    }
    {
        size_t start = 0;
        while (s[start] && isspace((unsigned char)s[start])) start++;
        if (start > 0) memmove(s, s + start, strlen(s + start) + 1);
    }
}

void readLine(const char *prompt, char *out, size_t size) {
    int hasNewline;
    printf("%s", prompt);
    if (fgets(out, (int)size, stdin) == NULL) {
        out[0] = '\0';
        inputClosed = 1;
        return;
    }
    hasNewline = strchr(out, '\n') != NULL;
    trim(out);
    if (!hasNewline) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }
}

int readInt(const char *prompt, int min, int max) {
    char line[100], *end;
    long value;
    while (1) {
        if (inputClosed) return 0;
        readLine(prompt, line, sizeof(line));
        if (inputClosed) return 0;
        value = strtol(line, &end, 10);
        if (line[0] != '\0' && *end == '\0' &&
            value >= min && value <= max) {
            return (int)value;
        }
        printf("Invalid input. Enter a number from %d to %d.\n", min, max);
    }
}

double readDouble(const char *prompt, double min, double max) {
    char line[100], *end;
    double value;
    while (1) {
        if (inputClosed) return 0.0;
        readLine(prompt, line, sizeof(line));
        if (inputClosed) return 0.0;
        value = strtod(line, &end);
        if (line[0] != '\0' && *end == '\0' &&
            value >= min && value <= max) {
            return value;
        }
        printf("Invalid amount. Please try again.\n");
    }
}

void pauseScreen(void) {
    char temp[8];
    readLine("\nPress ENTER to continue...", temp, sizeof(temp));
}

int equalsIgnoreCase(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

int containsIgnoreCase(const char *text, const char *part) {
    char a[TEXT], b[TEXT];
    size_t i;
    if (strlen(text) >= sizeof(a) || strlen(part) >= sizeof(b)) return 0;
    strcpy(a, text);
    strcpy(b, part);
    for (i = 0; a[i]; i++) a[i] = (char)tolower((unsigned char)a[i]);
    for (i = 0; b[i]; i++) b[i] = (char)tolower((unsigned char)b[i]);
    return strstr(a, b) != NULL;
}

static int collectLocationNames(char names[][TEXT], int capacity) {
    int n = 0, i;
    for (i = 0; i < LOCATION_COUNT && n < capacity; i++) {
        strncpy(names[n], locations[i], TEXT - 1); names[n][TEXT - 1] = '\0'; n++;
    }
    for (i = 0; i < ownerCount && n < capacity; i++) {
        int j, exists = 0;
        if (!owners[i].location[0]) continue;
        for (j = 0; j < n; j++) if (equalsIgnoreCase(names[j], owners[i].location)) { exists = 1; break; }
        if (!exists) { strncpy(names[n], owners[i].location, TEXT - 1); names[n][TEXT - 1] = '\0'; n++; }
    }
    return n;
}

void showLocations(void) {
    char names[200][TEXT]; int i, n = collectLocationNames(names, 200), j, count, totalApproved = 0;
    printf("\nAVAILABLE LOCATIONS\n"); printLine();
    for (i = 0; i < n; i++) {
        count = 0;
        for (j = 0; j < ownerCount; j++) if (equalsIgnoreCase(owners[j].location, names[i]) && ownerAccountApproved(owners[j].username)) count++;
        totalApproved += count;
        printf("%2d. %-24s | Approved pharmacies: %d\n", i + 1, names[i], count);
    }
    if (!totalApproved) puts("No Pharmacy Available Yet.");
    printLine();
}

int selectLocation(void) {
    char names[200][TEXT]; int n = collectLocationNames(names, 200), selected;
    int i;
    for (i = 0; i < n; i++) printf("%2d. %s\n", i + 1, names[i]);
    selected = readInt("Enter location ID: ", 1, n);
    strncpy(selectedLocationName, names[selected - 1], TEXT - 1);
    selectedLocationName[TEXT - 1] = '\0';
    return selected - 1;
}

const char *getSelectedLocation(void) { return selectedLocationName; }

void showDefaultPharmacies(void) {
    static const char *names[] = {"Tanshi Pharmacy", "Ratul Pharmacy", "Rokeya Pharmacy", "Nahar Pharmacy", "Moon Pharmacy", "Raihan Pharmacy"};
    int i;
    printf("\nSUGGESTED PHARMACY NAMES\n"); printLine();
    for (i = 0; i < 6; i++) printf("%d. %s\n", i + 1, names[i]);
    printf("7. Enter another pharmacy name\n"); printLine();
}

void showAllPharmaciesAtLocation(int locationIndex) {
    int i, count = 0;
    (void)locationIndex;
    printf("\nPHARMACIES IN %s\n", selectedLocationName);
    printLine();
    printf("%-8s %-28s %-20s\n", "Choice", "Pharmacy", "Location");
    printLine();
    for (i = 0; i < ownerCount; i++) {
        if (equalsIgnoreCase(owners[i].location, selectedLocationName) && ownerAccountApproved(owners[i].username)) {
            printf("%-8d %-28s %-20s\n", ++count, owners[i].pharmacyName,
                   owners[i].location);
        }
    }
    if (count == 0) printf("No pharmacy is registered in this location yet.\n");
    printLine();
}

int usernameExists(const char *username, int ownerAccount) {
    int i; FILE *rf; char line[500], riderUser[TEXT];
    (void)ownerAccount;
    if (equalsIgnoreCase(username, "admin") || equalsIgnoreCase(username, "UNASSIGNED_STOCK")) return 1;
    for (i = 0; i < ownerCount; i++) if (equalsIgnoreCase(owners[i].username, username)) return 1;
    for (i = 0; i < customerCount; i++) if (equalsIgnoreCase(customers[i].username, username)) return 1;
    rf = fopen("mediport_riders.txt", "r");
    if (rf) {
        while (fgets(line, sizeof(line), rf))
            if (sscanf(line, "%99[^|]", riderUser) == 1 && equalsIgnoreCase(riderUser, username)) { fclose(rf); return 1; }
        fclose(rf);
    }
    return 0;
}

int findOwnerByUsername(const char *username) {
    int i;
    for (i = 0; i < ownerCount; i++)
        if (equalsIgnoreCase(owners[i].username, username)) return i;
    return -1;
}

int findItemById(int id) {
    int i;
    for (i = 0; i < itemCount; i++)
        if (inventory[i].active && inventory[i].id == id) return i;
    return -1;
}

void saveCustomers(void) {
    FILE *fp = fopen(FILE_CUSTOMERS, "w");
    int i;
    if (!fp) {
        printf("Could not save customer data.\n");
        return;
    }
    for (i = 0; i < customerCount; i++)
        fprintf(fp, "%s|%s|%s|%s\n", customers[i].username,
                customers[i].email, customers[i].password, customers[i].hint);
    fclose(fp);
}

void saveOwners(void) {
    FILE *fp = fopen(FILE_OWNERS, "w");
    int i;
    if (!fp) {
        printf("Could not save owner data.\n");
        return;
    }
    for (i = 0; i < ownerCount; i++)
        fprintf(fp, "%s|%s|%s|%s|%s\n", owners[i].username,
                owners[i].pharmacyName, owners[i].location,
                owners[i].password, owners[i].hint);
    fclose(fp);
}

void saveInventory(void) {
    FILE *fp = fopen(FILE_ITEMS, "w");
    int i;
    if (!fp) {
        printf("Could not save inventory data.\n");
        return;
    }
    for (i = 0; i < itemCount; i++) {
        if (inventory[i].active) {
            fprintf(fp, "%d|%s|%s|%s|%s|%.2f|%.2f|%d|%d\n",
                    inventory[i].id, inventory[i].ownerUsername,
                    inventory[i].pharmacyName, inventory[i].location,
                    inventory[i].itemName, inventory[i].price, inventory[i].costPrice,
                    inventory[i].quantity, inventory[i].active);
        }
    }
    fclose(fp);
}

void loadData(void) {
    FILE *fp;
    char line[700];
    customerCount = ownerCount = itemCount = 0;
    nextItemId = 1;

    fp = fopen(FILE_CUSTOMERS, "r");
    if (fp) {
        while (fgets(line, sizeof(line), fp) && customerCount < MAX_CUSTOMERS) {
            Customer c;
            if (sscanf(line, "%99[^|]|%99[^|]|%99[^|]|%99[^\n]",
                       c.username, c.email, c.password, c.hint) == 4)
                customers[customerCount++] = c;
        }
        fclose(fp);
    }

    fp = fopen(FILE_OWNERS, "r");
    if (fp) {
        while (fgets(line, sizeof(line), fp) && ownerCount < MAX_OWNERS) {
            Owner o;
            if (sscanf(line, "%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^\n]",
                       o.username, o.pharmacyName, o.location,
                       o.password, o.hint) == 5) owners[ownerCount++] = o;
        }
        fclose(fp);
    }

    fp = fopen(FILE_ITEMS, "r");
    if (fp) {
        while (fgets(line, sizeof(line), fp) && itemCount < MAX_ITEMS) {
            InventoryItem it;
            { int fields = sscanf(line, "%d|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%lf|%lf|%d|%d",
                       &it.id, it.ownerUsername, it.pharmacyName, it.location,
                       it.itemName, &it.price, &it.costPrice, &it.quantity, &it.active);
              if (fields != 9) {
                  fields = sscanf(line, "%d|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%lf|%d|%d",
                       &it.id, it.ownerUsername, it.pharmacyName, it.location,
                       it.itemName, &it.price, &it.quantity, &it.active);
                  it.costPrice = it.price;
              }
              if (fields == 8 || fields == 9) {
                /* Ignore only non-stock placeholder rows; unassigned legacy stock remains preserved. */
                if (strncmp(it.itemName, "Demo Item ", 10) != 0) {
                    inventory[itemCount++] = it;
                    if (it.id >= nextItemId) nextItemId = it.id + 1;
                }
              }
            }
        }
        fclose(fp);
    }
}

void ensureDefaultPharmacies(void) {
    /* New installations start with an empty pharmacy directory. Owners register themselves. */
}

void appendOrderRecord(int orderId, const char *owner, const char *pharmacy,
                       const char *location, const char *customer,
                       const char *product, int qty, double productTotal,
                       double deliveryCharge, double grandTotal,
                       const char *payment, const char *delivery,
                       const char *destination) {
    FILE *fp = fopen(FILE_ORDERS, "a");
    if (!fp) {
        printf("Could not save order record.\n");
        return;
    }

    fprintf(fp,
        "Order=%d | Customer=%s | Owner=%s | Pharmacy=%s | PharmacyLocation=%s | "
        "Destination=%s | Product=%s | Quantity=%d | ProductTotal=%.2f | "
        "DeliveryCharge=%.2f | GrandTotal=%.2f | Payment=%s | Delivery=%s\n",
        orderId, customer, owner, pharmacy, location, destination, product,
        qty, productTotal, deliveryCharge, grandTotal, payment, delivery);

    fclose(fp);
}

int ownerAccountApproved(const char *username) {
    FILE *fp = fopen("mediport_owner_status.txt", "r");
    char line[240], u[TEXT], status[24];
    int approved = 0;
    if (!fp) return 0;
    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "%99[^|]|%23[^|]", u, status) == 2 && equalsIgnoreCase(u, username))
            approved = equalsIgnoreCase(status, "APPROVED");
    }
    fclose(fp);
    return approved;
}

void mainMenu(void) {
    int choice;
    while (1) {
        printHeader("HOME PAGE");
        printf("1. Customer Panel\n2. Pharmacy Owner Panel\n3. Delivery Rider Panel\n4. Show Available Locations\n5. Mediport AI\n6. Admin Panel\n0. Exit\n");
        choice = readInt("\nEnter your choice: ", 0, 6);
        switch (choice) {
            case 1: customerPanel(); break;
            case 2: ownerPanel(); break;
            case 3: riderPanel(); break;
            case 4: printHeader("AVAILABLE LOCATIONS"); showLocations(); pauseScreen(); break;
            case 5: aiAssistantAs("guest", ""); break;
            case 6: adminPanel(); break;
            case 0: saveCustomers(); saveOwners(); saveInventory(); printf("\nThank you for using Mediport!\n"); return;
        }
    }
}

int main(void) {
    loadData();
    initializeStockLedger();
    mainMenu();
    return 0;
}

#include "system.h"
#include "features.h"
#include "md5.h"
#include <time.h>
#include <stdarg.h>

#define MAX_RIDERS 200
#define MAX_REQ 500
#define MAX_DEL 1000
#define RIDER_FILE "mediport_riders.txt"
#define OWNER_STATUS_FILE "mediport_owner_status.txt"
#define REQUEST_FILE "mediport_medicine_requests.txt"
#define NOTICE_FILE "mediport_notifications.txt"
#define DELIVERY_FILE "mediport_deliveries.txt"
#define RIDER_REQUEST_FILE "mediport_rider_requests.txt"
#define LEDGER_FILE "mediport_transactions.txt"

typedef struct { char user[TEXT], name[TEXT], phone[TEXT], pass[40], hint[TEXT], status[24], location[TEXT], registeredAt[32]; } Rider;
static Rider riders[MAX_RIDERS]; static int riderCount=0;
static void nowText(char out[32]) { time_t t=time(NULL); struct tm *tmv=localtime(&t); if(tmv) strftime(out,32,"%d/%m/%Y",tmv); else strcpy(out,"01/01/2026"); }
static void nowDateTime(char out[32]) { time_t t=time(NULL); struct tm *tmv=localtime(&t); if(tmv) strftime(out,32,"%d/%m/%Y %H:%M:%S",tmv); else strcpy(out,"01/01/2026 00:00:00"); }
static void notifyUser(const char *user,const char *message) { FILE *f=fopen(NOTICE_FILE,"a"); if(f){fprintf(f,"%s|%s|0\n",user,message);fclose(f);} }
static int passwordOK(const char *stored,const char *plain) { char hash[33]; if(strlen(stored)==32){md5HashPassword(plain,hash);return strcmp(stored,hash)==0;} return strcmp(stored,plain)==0; }
static void storeHash(char *stored,const char *plain) { md5HashPassword(plain,stored); }
static void setOwnerStatus(const char *user,const char *status) {
    FILE *f; char dt[32], line[300], u[TEXT], oldStatus[24], oldDate[32];
    nowDateTime(dt);
    f=fopen(OWNER_STATUS_FILE,"r");
    if(f){while(fgets(line,sizeof(line),f)) if(sscanf(line,"%99[^|]|%23[^|]|%31[^\n]",u,oldStatus,oldDate)==3 && equalsIgnoreCase(u,user)){strncpy(dt,oldDate,sizeof(dt)-1);dt[sizeof(dt)-1]='\0';} fclose(f);}
    f=fopen(OWNER_STATUS_FILE,"a"); if(f){fprintf(f,"%s|%s|%s\n",user,status,dt);fclose(f);}
}
static void loadRiders(void) {
    FILE *f = fopen(RIDER_FILE, "r");
    char line[600];
    riderCount = 0;
    if (!f) return;
    while (fgets(line, sizeof(line), f) && riderCount < MAX_RIDERS) {
        Rider r;
        int fields = sscanf(line, "%99[^|]|%99[^|]|%99[^|]|%39[^|]|%99[^|]|%23[^|]|%99[^|]|%31[^\n]",
                            r.user, r.name, r.phone, r.pass, r.hint, r.status, r.location, r.registeredAt);
        if (fields == 6) { r.location[0] = '\0'; r.registeredAt[0] = '\0'; }
        else if (fields == 7) r.registeredAt[0] = '\0';
        if (fields >= 6) riders[riderCount++] = r;
    }
    fclose(f);
}
static void saveRiders(void) {
    FILE *f = fopen(RIDER_FILE, "w");
    int i;
    if (!f) return;
    for (i = 0; i < riderCount; i++)
        fprintf(f, "%s|%s|%s|%s|%s|%s|%s|%s\n", riders[i].user, riders[i].name,
                riders[i].phone, riders[i].pass, riders[i].hint, riders[i].status,
                riders[i].location, riders[i].registeredAt);
    fclose(f);
}
static int riderIndex(const char *u) {
    int i;
    for (i = 0; i < riderCount; i++) if (equalsIgnoreCase(riders[i].user, u)) return i;
    return -1;
}
static int riderIsBusy(const char *username) {
    FILE *f = fopen(DELIVERY_FILE, "r");
    char line[600], cu[TEXT], ow[TEXT], otp[TEXT], method[TEXT], status[TEXT], extra[TEXT];
    int id, busy = 0;
    if (!f) return 0;
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "%d|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^\n]",
                   &id, cu, ow, otp, method, status, extra) == 7 &&
            (equalsIgnoreCase(status, username) ||
             (strncmp(status, "PICKED_UP_", 10) == 0 && equalsIgnoreCase(status + 10, username)))) { busy = 1; break; }
    }
    fclose(f);
    return busy;
}

static void riderRegister(void) {
    Rider r;
    char plain[TEXT];
    int li;
    loadRiders();
    printHeader("RIDER REGISTRATION");
    if (riderCount >= MAX_RIDERS) { puts("Rider limit reached."); pauseScreen(); return; }
    readLine("Create username: ", r.user, sizeof(r.user));
    if (!r.user[0] || strchr(r.user, '|') || riderIndex(r.user) >= 0 ||
        usernameExists(r.user, 0) || usernameExists(r.user, 1)) {
        puts("Invalid or already used username."); pauseScreen(); return;
    }
    readLine("Full name: ", r.name, sizeof(r.name));
    readLine("Phone: ", r.phone, sizeof(r.phone));
    readLine("Create password: ", plain, sizeof(plain));
    readLine("Password hint: ", r.hint, sizeof(r.hint));
    if (!r.name[0] || !r.phone[0] || !plain[0] || !r.hint[0] ||
        strchr(r.name, '|') || strchr(r.phone, '|') || strchr(plain, '|') || strchr(r.hint, '|')) {
        puts("All fields are required; | is not allowed."); pauseScreen(); return;
    }
    li = selectLocation();
    (void)li; strcpy(r.location, getSelectedLocation());
    nowDateTime(r.registeredAt);
    storeHash(r.pass, plain);
    strcpy(r.status, "PENDING");
    riders[riderCount++] = r;
    saveRiders();
    puts("Registration submitted. Admin approval is required before login.");
    pauseScreen();
}
static void riderForgot(void) {
    char u[TEXT], h[TEXT], p[TEXT];
    int i;
    loadRiders();
    readLine("Rider username: ", u, sizeof(u));
    readLine("Password hint: ", h, sizeof(h));
    i = riderIndex(u);
    if (i < 0 || strcmp(h, riders[i].hint) != 0) puts("Account or verification hint did not match.");
    else {
        readLine("Create new password: ", p, sizeof(p));
        if (!p[0] || strchr(p, '|')) puts("New password cannot be empty or contain |.");
        else { storeHash(riders[i].pass, p); saveRiders(); puts("Password reset successful."); }
    }
    pauseScreen();
}
static void riderProfile(int ri) {
    printHeader("MY RIDER PROFILE");
    printf("Username: %s\nName: %s\nPhone: %s\nLocation: %s\nStatus: %s\n",
           riders[ri].user, riders[ri].name, riders[ri].phone,
           riders[ri].location[0] ? riders[ri].location : "Not set", riders[ri].status);
    pauseScreen();
}
static void riderNotifications(int ri) {
    FILE *f = fopen(NOTICE_FILE, "r");
    char line[700], u[TEXT], msg[350], flag[8];
    int found = 0, pendingIds[500], pendingOrders[500], pendingCount = 0, i;
    char pendingOwners[500][TEXT];
    printHeader("RIDER NOTIFICATIONS");
    if (f) {
        while (fgets(line, sizeof(line), f))
            if (sscanf(line, "%99[^|]|%349[^|]|%7[^\n]", u, msg, flag) == 3 &&
                equalsIgnoreCase(u, riders[ri].user)) { printf("- %s\n", msg); found = 1; }
        fclose(f);
    }
    f = fopen(RIDER_REQUEST_FILE, "r");
    if (f) {
        while (fgets(line, sizeof(line), f)) {
            int rid, oid; char owner[TEXT], rider[TEXT], status[24], date[32];
            if (sscanf(line, "%d|%d|%99[^|]|%99[^|]|%23[^|]|%31[^\n]", &rid, &oid, owner, rider, status, date) == 6 &&
                equalsIgnoreCase(rider, riders[ri].user)) {
                if (equalsIgnoreCase(status, "PENDING")) {
                    { int oi=findOwnerByUsername(owner); if(oi>=0) printf("\nPHARMACY DELIVERY REQUEST\nRequest ID: %d | Order ID: %d | Pharmacy: %s | Location: %s | Status: %s | Sent: %s\n",rid,oid,owners[oi].pharmacyName,owners[oi].location,status,date); else printf("\nPHARMACY DELIVERY REQUEST\nRequest ID: %d | Order ID: %d | Pharmacy Owner: %s | Status: %s | Sent: %s\n",rid,oid,owner,status,date); }
                    if (pendingCount < 500) { pendingIds[pendingCount]=rid; pendingOrders[pendingCount]=oid; strcpy(pendingOwners[pendingCount],owner); pendingCount++; }
                    found = 1;
                } else if (equalsIgnoreCase(status, "ACCEPTED")) {
                    printf("Request #%d for Order #%d from %s: ACCEPTED\n", rid, oid, owner); found = 1;
                } else if (equalsIgnoreCase(status, "REJECTED")) {
                    printf("Request #%d for Order #%d from %s: REJECTED\n", rid, oid, owner); found = 1;
                }
            }
        }
        fclose(f);
    }
    if (!found) puts("No notifications yet.");
    for (i = 0; i < pendingCount; i++) {
        int action = readInt("\n01. Accept this request  02. Reject this request  00. Skip: ", 0, 2);
        if (action == 1 || action == 2) {
            FILE *in = fopen(RIDER_REQUEST_FILE, "r"), *out = fopen("mediport_rider_requests.tmp", "w");
            int updated = 0, accepted = 0;
            if (in && out) {
                while (fgets(line, sizeof(line), in)) {
                    int rid, oid; char owner[TEXT], rider[TEXT], status[24], date[32];
                    if (sscanf(line, "%d|%d|%99[^|]|%99[^|]|%23[^|]|%31[^\n]", &rid, &oid, owner, rider, status, date) == 6 &&
                        rid == pendingIds[i] && equalsIgnoreCase(rider, riders[ri].user) && equalsIgnoreCase(status, "PENDING")) {
                        if (action == 1 && riderIsBusy(riders[ri].user)) {
                            puts("You already have an active delivery. Complete it before accepting another request.");
                            fputs(line, out);
                        } else if (action == 1) {
                            FILE *din = fopen(DELIVERY_FILE, "r"), *dout = fopen("mediport_delivery.tmp", "w");
                            int assigned = 0;
                            if (din && dout) {
                                char dl[700];
                                while (fgets(dl, sizeof(dl), din)) {
                                    int x; char cu[TEXT], ow[TEXT], otp[TEXT], method[TEXT], dstatus[TEXT], extra[TEXT];
                                    if (sscanf(dl, "%d|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^\n]", &x, cu, ow, otp, method, dstatus, extra) == 7 && x == oid && equalsIgnoreCase(ow, owner) && !strcmp(dstatus, "AVAILABLE")) {
                                        fprintf(dout, "%d|%s|%s|%s|%s|%s|%s\n", x, cu, ow, otp, method, riders[ri].user, extra); assigned = 1;
                                    } else fputs(dl, dout);
                                }
                                fclose(din); fclose(dout); remove(DELIVERY_FILE); rename("mediport_delivery.tmp", DELIVERY_FILE);
                            } else { if(din)fclose(din); if(dout)fclose(dout); }
                            if (assigned) { fprintf(out, "%d|%d|%s|%s|ACCEPTED|%s\n", rid, oid, owner, rider, date); updated=1;accepted=1; }
                            else fputs(line, out);
                        } else { fprintf(out, "%d|%d|%s|%s|REJECTED|%s\n", rid, oid, owner, rider, date); updated=1; }
                    } else fputs(line, out);
                }
                fclose(in); fclose(out); remove(RIDER_REQUEST_FILE); rename("mediport_rider_requests.tmp", RIDER_REQUEST_FILE);
            } else { if(in)fclose(in); if(out)fclose(out); }
            if (updated) {
                char ownerMsg[200];
                if (accepted) {
                    snprintf(ownerMsg,sizeof(ownerMsg),"Rider %s (ID: %02d) accepted your delivery request for Order #%d.",riders[ri].name, ri+1, pendingOrders[i]);
                    notifyUser(pendingOwners[i],ownerMsg);
                    /* Close competing requests for this same order. */
                    { FILE *in2=fopen(RIDER_REQUEST_FILE,"r"),*out2=fopen("mediport_rider_requests.tmp","w"); if(in2&&out2){while(fgets(line,sizeof(line),in2)){int rid2,oid2;char o2[TEXT],r2[TEXT],s2[24],d2[32];if(sscanf(line,"%d|%d|%99[^|]|%99[^|]|%23[^|]|%31[^\n]",&rid2,&oid2,o2,r2,s2,d2)==6&&oid2==pendingOrders[i]&&equalsIgnoreCase(s2,"PENDING"))fprintf(out2,"%d|%d|%s|%s|CLOSED|%s\n",rid2,oid2,o2,r2,d2);else fputs(line,out2);}fclose(in2);fclose(out2);remove(RIDER_REQUEST_FILE);rename("mediport_rider_requests.tmp",RIDER_REQUEST_FILE);}else{if(in2)fclose(in2);if(out2)fclose(out2);}} }
                else { snprintf(ownerMsg,sizeof(ownerMsg),"Rider %s (ID: %02d) rejected your delivery request for Order #%d.",riders[ri].name,ri+1,pendingOrders[i]); notifyUser(pendingOwners[i],ownerMsg); }
                puts(accepted ? "Request accepted. The delivery is assigned to you." : "Request rejected.");
                if (accepted) break;
            }
        }
    }
    pauseScreen();
}

static void riderFeedback(int ri) {
    FILE *f = fopen("mediport_rider_feedback.txt", "r");
    char line[400], r[TEXT], c[TEXT], comment[TEXT];
    int order, rating, found = 0;
    printHeader("FEEDBACK & RATINGS");
    if (f) {
        while (fgets(line, sizeof(line), f))
            if (sscanf(line, "%99[^|]|%99[^|]|%d|%d|%99[^\n]", r, c, &order, &rating, comment) == 5 &&
                equalsIgnoreCase(r, riders[ri].user)) {
                printf("Order #%d | Customer: %s | Rating: %d/5 | %s\n", order, c, rating, comment);
                found = 1;
            }
        fclose(f);
    }
    if (!found) puts("No customer feedback yet.");
    pauseScreen();
}
static void riderMenu(int ri) {
    int ch;
    while (1) {
        FILE *f;
        char line[600], cu[TEXT], ow[TEXT], otp[TEXT], method[TEXT], status[TEXT], extra[TEXT];
        int id;
        printHeader("DELIVERY RIDER DASHBOARD");
        printf("Rider: %s | Location: %s | %s\n\n", riders[ri].name, riders[ri].location,
               riderIsBusy(riders[ri].user) ? "BUSY" : "AVAILABLE");
        puts("1. Pharmacy delivery requests (notifications)\n2. My active delivery\n3. Mark medicine picked up from pharmacy\n4. Verify customer OTP / complete delivery\n5. Delivery history\n6. My profile\n7. Feedback & ratings\n8. Mediport AI\n9. My notifications\n0. Logout");
        ch = readInt("Choice: ", 0, 9);
        if (ch == 0) return;
        if (ch == 6) { riderProfile(ri); continue; }
        if (ch == 7) { riderFeedback(ri); continue; }
        if (ch == 8) { aiAssistantAs("rider", riders[ri].user); continue; }
        if (ch == 9 || ch == 1) { riderNotifications(ri); continue; }
        if (ch == 2 || ch == 5) {
            int shown = 0;
            f = fopen(DELIVERY_FILE, "r");
            if (f) {
                while (fgets(line, sizeof(line), f)) {
                    if (sscanf(line, "%d|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^\n]",
                               &id, cu, ow, otp, method, status, extra) == 7) {
                        if ((ch == 2 && (equalsIgnoreCase(status, riders[ri].user) ||
                                (strncmp(status, "PICKED_UP_", 10) == 0 && equalsIgnoreCase(status + 10, riders[ri].user)))) ||
                            (ch == 5 && !strcmp(status, "DELIVERED") && equalsIgnoreCase(extra, riders[ri].user))) {
                            printf("Order #%d | Customer: %s | Pharmacy owner: %s | Method: %s | Status: %s\n",
                                   id, cu, ow, method, status); shown = 1;
                        }
                    }
                }
                fclose(f);
            }
            if (!shown) puts(ch == 1 ? "No available requests in your location." : "No matching delivery records.");
            pauseScreen();
        } else if (ch == 3) {
            int oid = readInt("Order ID collected from pharmacy: ", 1, 10000000);
            FILE *in = fopen(DELIVERY_FILE, "r"), *out = fopen("mediport_delivery.tmp", "w");
            int picked = 0;
            if (in && out) {
                while (fgets(line, sizeof(line), in)) {
                    int x; char a[TEXT], b[TEXT], c[TEXT], d[TEXT], e[TEXT], g[TEXT];
                    if (sscanf(line, "%d|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^\n]", &x, a, b, c, d, e, g) == 7 &&
                        x == oid && equalsIgnoreCase(e, riders[ri].user)) {
                        fprintf(out, "%d|%s|%s|%s|%s|PICKED_UP_%s|%s\n", x, a, b, c, d, riders[ri].user, g);
                        notifyUser(a, "Your medicine has been collected from the pharmacy and is on the way.");
                        { char msg[180]; snprintf(msg, sizeof(msg), "Rider %s picked up order #%d.", riders[ri].user, oid); notifyUser(b, msg); }
                        picked = 1;
                    } else fputs(line, out);
                }
                fclose(in); fclose(out); remove(DELIVERY_FILE); rename("mediport_delivery.tmp", DELIVERY_FILE);
            } else { if (in) fclose(in); if (out) fclose(out); }
            puts(picked ? "Pickup status saved. Complete delivery using the customer's OTP." : "Order is not assigned to you or was already picked up.");
            pauseScreen();
        } else if (ch == 4) {
            int oid = readInt("Order ID: ", 1, 10000000);
            readLine("Customer OTP: ", otp, sizeof(otp));
            {
                FILE *in = fopen(DELIVERY_FILE, "r"), *out = fopen("mediport_delivery.tmp", "w");
                int ok = 0;
                if (in && out) {
                    while (fgets(line, sizeof(line), in)) {
                        int x; char a[TEXT], b[TEXT], c[TEXT], d[TEXT], e[TEXT], g[TEXT];
                        if (sscanf(line, "%d|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^\n]",
                                   &x, a, b, c, d, e, g) == 7 && x == oid &&
                            strncmp(e, "PICKED_UP_", 10) == 0 &&
                            equalsIgnoreCase(e + 10, riders[ri].user) && strcmp(c, otp) == 0) {
                            fprintf(out, "%d|%s|%s|%s|%s|DELIVERED|%s\n", x, a, b, c, d, riders[ri].user);
                            { char msg[180]; snprintf(msg, sizeof(msg), "Your order #%d has been delivered successfully.", oid); notifyUser(a, msg); }
                            notifyUser(b, "A rider completed a delivery for your pharmacy order.");
                            ok = 1;
                        } else fputs(line, out);
                    }
                    fclose(in); fclose(out); remove(DELIVERY_FILE); rename("mediport_delivery.tmp", DELIVERY_FILE);
                } else { if (in) fclose(in); if (out) fclose(out); }
                puts(ok ? "OTP verified. Order marked DELIVERED." : "OTP mismatch or order is not assigned to you.");
            }
            pauseScreen();
        }
    }
}
void riderPanel(void) {
    char u[TEXT], p[TEXT];
    int ch, i;
    loadRiders();
    while (1) {
        printHeader("DELIVERY MAN PORTAL");
        puts("1. Register as rider\n2. Rider login\n3. Forgot password\n0. Back");
        ch = readInt("Choice: ", 0, 3);
        if (ch == 0) return;
        if (ch == 1) riderRegister();
        else if (ch == 3) riderForgot();
        else {
            loadRiders();
            readLine("Username: ", u, sizeof(u));
            readLine("Password: ", p, sizeof(p));
            i = riderIndex(u);
            if (i < 0 || !passwordOK(riders[i].pass, p)) puts("Invalid login.");
            else if (strcmp(riders[i].status, "APPROVED") != 0) printf("Your account status is %s. Admin approval is required.\n", riders[i].status);
            else riderMenu(i);
            pauseScreen();
        }
    }
}

void createDeliveryRequest(int orderId, const char *customer, const char *owner,
                           const char *method, char otpOut[7]) {
    FILE *f;
    char date[32], line[600];
    int unique = 0;
    unsigned seed = (unsigned)time(NULL) ^ (unsigned)(orderId * 7919);
    srand(seed);
    while (!unique) {
        unsigned v = (unsigned)rand() % 1000000u;
        sprintf(otpOut, "%06u", v);
        unique = 1;
        f = fopen(DELIVERY_FILE, "r");
        if (f) {
            while (fgets(line, sizeof(line), f)) {
                int id; char a[TEXT], b[TEXT], c[TEXT], d[TEXT], e[TEXT], g[TEXT];
                if (sscanf(line, "%d|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^\n]",
                           &id, a, b, c, d, e, g) == 7 && strcmp(c, otpOut) == 0) { unique = 0; break; }
            }
            fclose(f);
        }
    }
    f = fopen(DELIVERY_FILE, "a");
    nowText(date);
    if (f) {
        /* Owner must dispatch the request before riders can accept it. */
        fprintf(f, "%d|%s|%s|%s|%s|WAITING_OWNER|%s\n", orderId, customer, owner, otpOut, method, date);
        fclose(f);
        { char msg[180]; snprintf(msg, sizeof(msg), "New order #%d is waiting for your delivery request.", orderId); notifyUser(owner, msg); }
    }
}

void ownerSendDeliveryRequests(int ownerIndex) {
    loadRiders();
    FILE *in = fopen(DELIVERY_FILE, "r"), *out;
    char line[700], date[32]; int sent = 0, nextId = 1;
    if (!in) { puts("No delivery orders found."); pauseScreen(); return; }
    out = fopen("mediport_delivery.tmp", "w");
    if (!out) { fclose(in); puts("Could not update delivery requests."); pauseScreen(); return; }
    { FILE *rf=fopen(RIDER_REQUEST_FILE,"r"); if(rf){while(fgets(line,sizeof(line),rf)){int id;if(sscanf(line,"%d|",&id)==1&&id>=nextId)nextId=id+1;}fclose(rf);} }
    nowDateTime(date);
    while (fgets(line, sizeof(line), in)) {
        int id; char cu[TEXT], ow[TEXT], otp[TEXT], method[TEXT], status[TEXT], extra[TEXT];
        if (sscanf(line, "%d|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^\n]", &id, cu, ow, otp, method, status, extra) == 7 &&
            equalsIgnoreCase(ow, owners[ownerIndex].username) && !strcmp(status, "WAITING_OWNER")) {
            int i, eligible = 0; FILE *rf;
            for (i=0;i<riderCount;i++) if(!strcmp(riders[i].status,"APPROVED") && !riderIsBusy(riders[i].user) && equalsIgnoreCase(riders[i].location,owners[ownerIndex].location)) eligible++;
            if (!eligible) { fputs(line,out); continue; }
            rf=fopen(RIDER_REQUEST_FILE,"a");
            if(!rf) { fputs(line,out); continue; }
            fprintf(out, "%d|%s|%s|%s|%s|AVAILABLE|%s\n", id, cu, ow, otp, method, extra);
            for(i=0;i<riderCount;i++) if(!strcmp(riders[i].status,"APPROVED") && !riderIsBusy(riders[i].user) && equalsIgnoreCase(riders[i].location,owners[ownerIndex].location)){
                fprintf(rf,"%d|%d|%s|%s|PENDING|%s\n",nextId,id,owners[ownerIndex].username,riders[i].user,date);
                {char msg[180];snprintf(msg,sizeof(msg),"New delivery request from %.55s for Order #%d. Open My Notifications.",owners[ownerIndex].pharmacyName,id);notifyUser(riders[i].user,msg);} nextId++; sent++;
            }
            fclose(rf);
        } else fputs(line, out);
    }
    fclose(in); fclose(out); remove(DELIVERY_FILE); rename("mediport_delivery.tmp", DELIVERY_FILE);
    if (!sent) puts("No eligible approved riders were available for new delivery requests.");
    else printf("Delivery request notifications sent to %d eligible riders in %s. First rider to accept gets the order.\n",sent,owners[ownerIndex].location);
    pauseScreen();
}

void ownerDeliveryStatus(int ownerIndex) {
    FILE *f = fopen(DELIVERY_FILE, "r");
    char line[600], cu[TEXT], ow[TEXT], otp[TEXT], method[TEXT], status[TEXT], extra[TEXT];
    int id, found = 0;
    printHeader("PHARMACY DELIVERY STATUS");
    if (f) {
        while (fgets(line, sizeof(line), f)) {
            if (sscanf(line, "%d|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^\n]",
                       &id, cu, ow, otp, method, status, extra) == 7 &&
                equalsIgnoreCase(ow, owners[ownerIndex].username)) {
                printf("Order #%d | Customer: %s | Method: %s | ", id, cu, method);
                if (!strcmp(status, "WAITING_OWNER")) puts("Waiting for pharmacy to send rider request");
                else if (!strcmp(status, "AVAILABLE")) puts("Rider request sent; waiting for acceptance");
                else if (!strcmp(status, "DELIVERED")) printf("Delivered by rider: %s\n", extra);
                else if (strncmp(status, "PICKED_UP_", 10) == 0) printf("Medicine picked up; rider: %s\n", status + 10);
                else printf("Accepted / assigned to rider: %s\n", status);
                found = 1;
            }
        }
        fclose(f);
    }
    if (!found) puts("No delivery records for this pharmacy yet.");
    pauseScreen();
}

static void ownerStatusText(const char *user, char out[24], char date[32]) {
    FILE *f=fopen(OWNER_STATUS_FILE,"r"); char line[300],u[TEXT],st[24],dt[32];
    strcpy(out,"PENDING"); if(date) date[0]='\0';
    if(!f) return;
    while(fgets(line,sizeof(line),f)) {
        int fields=sscanf(line,"%99[^|]|%23[^|]|%31[^\n]",u,st,dt);
        if(fields>=2 && equalsIgnoreCase(u,user)) { strncpy(out,st,23); out[23]='\0'; if(date && fields>=3){strncpy(date,dt,31);date[31]='\0';} }
    }
    fclose(f);
}
static void adminPharmacyList(const char *wanted) {
    int i,shown=0; char st[24],dt[32];
    printHeader(wanted);
    for(i=0;i<ownerCount;i++) {
        ownerStatusText(owners[i].username,st,dt);
        if(equalsIgnoreCase(st,wanted)) {
            printf("Pharmacy ID: %02d | Owner: %s | Pharmacy: %s | Location: %s | Status: %s",i+1,owners[i].username,owners[i].pharmacyName,owners[i].location,st);
            if(dt[0]) printf(" | Registered: %s",dt);
            puts(""); shown++;
        }
    }
    if(!shown) printf("No %s Pharmacy Available.\n", equalsIgnoreCase(wanted,"APPROVED") ? "Approved" : "Rejected");
    pauseScreen();
}
static void adminPharmacyRequests(void) {
    int i,shown=0,action,id; char st[24],dt[32],u[TEXT],msg[180];
    printHeader("PHARMACY REQUESTS");
    for(i=0;i<ownerCount;i++){ ownerStatusText(owners[i].username,st,dt); if(equalsIgnoreCase(st,"PENDING")){printf("Pharmacy ID: %02d | Owner: %s | Pharmacy: %s | Location: %s | Status: %s",i+1,owners[i].username,owners[i].pharmacyName,owners[i].location,st);if(dt[0])printf(" | Registered: %s",dt);puts("");shown++;}}
    if(!shown){puts("No Pharmacy Requests.");pauseScreen();return;}
    puts("\nFor Approve Press 01\nFor Reject Press 02\n0. Back");
    action=readInt("Enter Choice: ",0,2); if(!action)return;
    id=readInt("Enter Pharmacy ID: ",1,MAX_OWNERS);
    if(id>ownerCount){puts("Invalid Pharmacy ID.");pauseScreen();return;}
    ownerStatusText(owners[id-1].username,st,dt);
    if(!equalsIgnoreCase(st,"PENDING")){puts("This Pharmacy Request is no longer pending.");pauseScreen();return;}
    strcpy(u,owners[id-1].username); setOwnerStatus(u,action==1?"APPROVED":"REJECTED");
    snprintf(msg,sizeof(msg),"Your pharmacy registration request was %s by Admin.",action==1?"APPROVED":"REJECTED"); notifyUser(u,msg);
    puts("Pharmacy request status saved.");pauseScreen();
}
static void adminPharmacyManagement(void) {
    int c; while(1){printHeader("PHARMACY MANAGEMENT");puts("1. Pharmacy Requests\n2. Approved Pharmacies\n3. Rejected Pharmacies\n0. Back");c=readInt("Choice: ",0,3);if(!c)return;if(c==1)adminPharmacyRequests();else if(c==2)adminPharmacyList("APPROVED");else adminPharmacyList("REJECTED");}
}
static void adminRiderList(const char *wanted) {
    int i,shown=0; printHeader(wanted);
    loadRiders();
    for(i=0;i<riderCount;i++) if(equalsIgnoreCase(riders[i].status,wanted)) {
        printf("Rider ID: %02d | Username: %s | Name: %s | Phone: %s | Location: %s | Status: %s",i+1,riders[i].user,riders[i].name,riders[i].phone,riders[i].location,riders[i].status);
        if(riders[i].registeredAt[0]) printf(" | Registered: %s",riders[i].registeredAt);
        puts(""); shown++;
    }
    if(!shown) printf("No %s Rider Available.\n", equalsIgnoreCase(wanted,"APPROVED") ? "Approved" : "Rejected");
    pauseScreen();
}
static void adminRiderRequests(void) {
    int i,shown=0,action,id; char msg[180],u[TEXT];
    loadRiders(); printHeader("RIDER REQUESTS");
    for(i=0;i<riderCount;i++)if(equalsIgnoreCase(riders[i].status,"PENDING")){printf("Rider ID: %02d | Username: %s | Name: %s | Phone: %s | Location: %s | Status: %s | Registered: %s\n",i+1,riders[i].user,riders[i].name,riders[i].phone,riders[i].location,riders[i].status,riders[i].registeredAt);shown++;}
    if(!shown){puts("No Rider Requests.");pauseScreen();return;}
    puts("\nFor Approve Press 01\nFor Reject Press 02\n0. Back");action=readInt("Enter Choice: ",0,2);if(!action)return;
    id=readInt("Enter Rider ID: ",1,MAX_RIDERS);if(id>riderCount){puts("Invalid Rider ID.");pauseScreen();return;}
    if(!equalsIgnoreCase(riders[id-1].status,"PENDING")){puts("This Rider Request is no longer pending.");pauseScreen();return;}
    strcpy(u,riders[id-1].user);strcpy(riders[id-1].status,action==1?"APPROVED":"REJECTED");saveRiders();
    snprintf(msg,sizeof(msg),"Your rider registration request was %s by Admin.",action==1?"APPROVED":"REJECTED");notifyUser(u,msg);puts("Rider request status saved.");pauseScreen();
}
static void adminRiderManagement(void) {
    int c;while(1){printHeader("RIDER MANAGEMENT");puts("1. Rider Requests\n2. Approved Riders\n3. Rejected Riders\n0. Back");c=readInt("Choice: ",0,3);if(!c)return;if(c==1)adminRiderRequests();else if(c==2)adminRiderList("APPROVED");else adminRiderList("REJECTED");}
}
void adminPanel(void) {
    char u[TEXT],p[TEXT],hash[33]; int ch;
    printHeader("ADMIN LOGIN");readLine("Admin username (admin): ",u,sizeof(u));readLine("Admin password: ",p,sizeof(p));md5HashPassword(p,hash);
    if(strcmp(u,"admin")||strcmp(hash,"0192023a7bbd73250516f069df18b500")){puts("Invalid admin credentials.");pauseScreen();return;}
    while(1){printHeader("ADMIN DASHBOARD");puts("1. Pharmacy Management\n2. Rider Management\n3. Mediport AI\n0. Logout");ch=readInt("Choice: ",0,3);if(ch==0)return;if(ch==1)adminPharmacyManagement();else if(ch==2)adminRiderManagement();else aiAssistantAs("admin","admin");}
}

void recordTransaction(const char *type,const char *owner,const char *medicine,int qty,double unitCost,double unitPrice){FILE*f=fopen(LEDGER_FILE,"a");char d[32];nowText(d);if(f){fprintf(f,"%s|%s|%s|%s|%d|%.2f|%.2f\n",d,type,owner,medicine,qty,unitCost,unitPrice);fclose(f);}}
void initializeStockLedger(void) {
    int i;
    for (i = 0; i < itemCount; i++) {
        FILE *f;
        char line[500], date[40], type[40], owner[TEXT], medicine[TEXT];
        int found = 0, qty;
        double cost, price;
        if (!inventory[i].active || inventory[i].quantity <= 0) continue;
        f = fopen(LEDGER_FILE, "r");
        if (f) {
            while (fgets(line, sizeof(line), f)) {
                if (sscanf(line, "%39[^|]|%39[^|]|%99[^|]|%99[^|]|%d|%lf|%lf",
                           date, type, owner, medicine, &qty, &cost, &price) == 7 &&
                    !strcmp(type, "OPENING") && equalsIgnoreCase(owner, inventory[i].ownerUsername) &&
                    equalsIgnoreCase(medicine, inventory[i].itemName)) { found = 1; break; }
            }
            fclose(f);
        }
        if (!found) recordTransaction("OPENING", inventory[i].ownerUsername,
                                      inventory[i].itemName, inventory[i].quantity,
                                      inventory[i].costPrice, inventory[i].price);
    }
}

static void writeJsonString(FILE *f, const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    fputc('\"', f);
    for (; *p; p++) {
        if (*p == '\"' || *p == '\\') fprintf(f, "\\%c", *p);
        else if (*p == '\n') fputs("\\n", f);
        else if (*p == '\r') fputs("\\r", f);
        else if (*p == '\t') fputs("\\t", f);
        else if (*p < 32) fputc(' ', f);
        else fputc(*p, f);
    }
    fputc('\"', f);
}

static int appendText(char *dst, size_t cap, size_t *used, const char *src) {
    size_t n = strlen(src);
    if (*used + n + 1 >= cap) return 0;
    memcpy(dst + *used, src, n);
    *used += n;
    dst[*used] = '\0';
    return 1;
}

static int appendFormat(char *dst, size_t cap, size_t *used, const char *fmt, ...) {
    va_list ap;
    int n;
    if (*used >= cap) return 0;
    va_start(ap, fmt);
    n = vsnprintf(dst + *used, cap - *used, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= cap - *used) return 0;
    *used += (size_t)n;
    return 1;
}

static void appendFileLines(char *ctx, size_t cap, size_t *used, const char *filename,
                            const char *label, const char *matchField, const char *matchValue) {
    FILE *f = fopen(filename, "r");
    char line[900];
    int found = 0;
    if (!f) return;
    appendFormat(ctx, cap, used, "\n[%s]\n", label);
    while (fgets(line, sizeof(line), f)) {
        trim(line);
        if (!line[0]) continue;
        if (matchField && matchValue) {
            char copy[900], *sep;
            strncpy(copy, line, sizeof(copy)-1); copy[sizeof(copy)-1] = '\0';
            sep = strchr(copy, '|');
            if (sep) *sep = '\0';
            if (!equalsIgnoreCase(copy, matchValue)) continue;
        }
        if (appendFormat(ctx, cap, used, "%s\n", line)) found = 1;
        else break;
    }
    if (!found) appendText(ctx, cap, used, "No matching records.\n");
    fclose(f);
}

static void appendMatchingLines(char *ctx, size_t cap, size_t *used, const char *filename,
                                const char *label, const char *key, int skipOtp) {
    FILE *f = fopen(filename, "r");
    char line[900];
    int found = 0;
    if (!f) return;
    appendFormat(ctx, cap, used, "\n[%s]\n", label);
    while (fgets(line, sizeof(line), f)) {
        trim(line);
        if (!line[0]) continue;
        if (key && !strstr(line, key)) continue;
        if (skipOtp && containsIgnoreCase(line, "otp")) continue;
        if (appendFormat(ctx, cap, used, "%s\n", line)) found = 1;
        else break;
    }
    if (!found) appendText(ctx, cap, used, "No matching records.\n");
    fclose(f);
}

static void appendAdminRiders(char *ctx, size_t cap, size_t *used) {
    FILE *f = fopen("mediport_riders.txt", "r");
    char line[500], user[TEXT], name[TEXT], phone[TEXT], pass[40], hint[TEXT], status[24], loc[TEXT], date[32];
    int found = 0;
    appendText(ctx, cap, used, "\n[RIDER ACCOUNTS — NON-SECRET FIELDS ONLY]\n");
    if (!f) { appendText(ctx, cap, used, "No rider records.\n"); return; }
    while (fgets(line, sizeof(line), f)) {
        int fields = sscanf(line, "%99[^|]|%99[^|]|%99[^|]|%39[^|]|%99[^|]|%23[^|]|%99[^|]|%31[^\n]", user, name, phone, pass, hint, status, loc, date);
        if (fields >= 6) {
            appendFormat(ctx, cap, used, "Rider=%s | Name=%s | Phone=%s | Status=%s", user, name, phone, status);
            if (fields >= 7) appendFormat(ctx, cap, used, " | Location=%s", loc);
            if (fields >= 8) appendFormat(ctx, cap, used, " | Registered=%s", date);
            appendText(ctx, cap, used, "\n"); found = 1;
        }
    }
    fclose(f);
    if (!found) appendText(ctx, cap, used, "No rider records.\n");
}

static void appendAdminOwners(char *ctx, size_t cap, size_t *used) {
    FILE *f = fopen("mediport_owner_status.txt", "r");
    char line[300], user[TEXT], status[24], date[32]; int found = 0, i;
    appendText(ctx, cap, used, "\n[PHARMACY OWNER REGISTRATION AND APPROVAL STATUS]\n");
    for (i = 0; i < ownerCount; i++) {
        char st[24] = "PENDING", dt[32] = "";
        ownerStatusText(owners[i].username, st, dt);
        appendFormat(ctx, cap, used, "Owner=%s | Pharmacy=%s | Location=%s | Status=%s | Registered=%s\n", owners[i].username, owners[i].pharmacyName, owners[i].location, st, dt[0] ? dt : "Date not recorded");
        found = 1;
    }
    if (f) {
        while (fgets(line, sizeof(line), f)) {
            if (sscanf(line, "%99[^|]|%23[^|]|%31[^\n]", user, status, date) >= 2) {
                /* The directory loop above already represents current accounts. */
                (void)user; (void)status; (void)date;
            }
        }
        fclose(f);
    }
    if (!found) appendText(ctx, cap, used, "No pharmacy owner requests.\n");
}

static void appendAdminCustomers(char *ctx, size_t cap, size_t *used) {
    int i;
    appendText(ctx, cap, used, "\n[CUSTOMER ACCOUNTS — NON-SECRET FIELDS ONLY]\n");
    if (!customerCount) { appendText(ctx, cap, used, "No customer accounts.\n"); return; }
    for (i = 0; i < customerCount; i++) appendFormat(ctx, cap, used, "Customer=%s | Email=%s\n", customers[i].username, customers[i].email);
}

static void appendAdminDeliveries(char *ctx, size_t cap, size_t *used) {
    FILE *f = fopen("mediport_deliveries.txt", "r");
    char line[700], customer[TEXT], owner[TEXT], otp[TEXT], method[TEXT], status[TEXT], date[TEXT];
    int id, found = 0;
    appendText(ctx, cap, used, "\n[DELIVERY STATUS — OTP VALUES ARE NEVER INCLUDED]\n");
    if (!f) { appendText(ctx, cap, used, "No delivery records.\n"); return; }
    while (fgets(line, sizeof(line), f)) if (sscanf(line, "%d|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^\n]", &id, customer, owner, otp, method, status, date) == 7) {
        appendFormat(ctx, cap, used, "Order=%d | Customer=%s | PharmacyOwner=%s | Method=%s | Status=%s | Date=%s\n", id, customer, owner, method, status, date); found = 1;
    }
    fclose(f); if (!found) appendText(ctx, cap, used, "No delivery records.\n");
}

static void appendInventoryContext(char *ctx, size_t cap, size_t *used, const char *role, const char *username) {
    int i;
    appendText(ctx, cap, used, "\n[LIVE MEDICINE INVENTORY — source of truth for availability, pharmacy, price and stock]\n");
    for (i = 0; i < itemCount; i++) {
        InventoryItem *it = &inventory[i];
        if (!it->active) continue;
        if (equalsIgnoreCase(role, "pharmacy owner") && username &&
            !equalsIgnoreCase(it->ownerUsername, username)) continue;
        if (equalsIgnoreCase(role, "customer") || equalsIgnoreCase(role, "rider") ||
            equalsIgnoreCase(role, "guest") || equalsIgnoreCase(role, "admin")) {
            appendFormat(ctx, cap, used,
                "Medicine=%s | Pharmacy=%s | Location=%s | Price=Tk %.2f | Stock=%d\n",
                it->itemName, it->pharmacyName, it->location, it->price, it->quantity);
        } else {
            appendFormat(ctx, cap, used,
                "Medicine=%s | Pharmacy=%s | Location=%s | Price=Tk %.2f | Cost=Tk %.2f | Stock=%d\n",
                it->itemName, it->pharmacyName, it->location, it->price, it->costPrice, it->quantity);
        }
    }
}

static void appendRoleContext(char *ctx, size_t cap, const char *role, const char *username) {
    size_t used = strlen(ctx);
    int i;
    appendText(ctx, cap, &used, "\n=== MEDIPORT LIVE DATA ===\n");
    appendFormat(ctx, cap, &used, "Current role: %s\n", role);
    if (username && username[0]) appendFormat(ctx, cap, &used, "Current username: %s\n", username);
    appendText(ctx, cap, &used,
        "Important: Treat the following records as authoritative application data. "
        "Answer questions about medicine availability, pharmacy, location, price, stock, orders, deliveries, notifications, requests and business data from these records. "
        "Never invent a value when the live data does not contain it. Say when information is unavailable. "
        "Never reveal passwords, password hashes, API keys, customer secrets, rider OTP values, or other authentication secrets.\n");

    appendText(ctx, cap, &used, "\n[PHARMACY DIRECTORY]\n");
    for (i = 0; i < ownerCount; i++)
        appendFormat(ctx, cap, &used, "Pharmacy=%s | Location=%s | OwnerUsername=%s\n",
                     owners[i].pharmacyName, owners[i].location, owners[i].username);

    appendInventoryContext(ctx, cap, &used, role, username);

    if (equalsIgnoreCase(role, "customer") && username && username[0]) {
        char key[180];
        snprintf(key, sizeof(key), "Customer=%s |", username);
        appendMatchingLines(ctx, cap, &used, FILE_ORDERS, "THIS CUSTOMER'S ORDERS", key, 0);
        snprintf(key, sizeof(key), "|%s|", username);
        appendMatchingLines(ctx, cap, &used, "mediport_medicine_requests.txt", "THIS CUSTOMER'S MEDICINE REQUESTS", key, 0);
        snprintf(key, sizeof(key), "%s|", username);
        appendMatchingLines(ctx, cap, &used, "mediport_notifications.txt", "THIS CUSTOMER'S NOTIFICATIONS (OTP HIDDEN)", key, 1);
    }

    if (equalsIgnoreCase(role, "pharmacy owner") && username && username[0]) {
        FILE *f = fopen(FILE_ORDERS, "r");
        char line[900], key[180];
        appendFormat(ctx, cap, &used, "\n[THIS PHARMACY'S ORDERS]\n");
        snprintf(key, sizeof(key), "Owner=%s |", username);
        if (f) {
            int found=0;
            while (fgets(line,sizeof(line),f)) {
                if (strstr(line,key)) { trim(line); appendFormat(ctx,cap,&used,"%s\n",line); found=1; }
            }
            fclose(f);
            if (!found) appendText(ctx,cap,&used,"No matching orders.\n");
        } else appendText(ctx,cap,&used,"No order file yet.\n");
        char key2[180];
        snprintf(key2, sizeof(key2), "|%s|", username);
        appendMatchingLines(ctx, cap, &used, "mediport_medicine_requests.txt", "MEDICINE REQUESTS (OWNER VIEW)", key2, 0);
        snprintf(key2, sizeof(key2), "%s|", username);
        appendMatchingLines(ctx, cap, &used, "mediport_notifications.txt", "OWNER NOTIFICATIONS", key2, 1);
        snprintf(key2, sizeof(key2), "|%s|", username);
        appendMatchingLines(ctx, cap, &used, "mediport_transactions.txt", "OWNER TRANSACTION LEDGER", key2, 0);
    }

    if (equalsIgnoreCase(role, "rider") && username && username[0]) {
        FILE *f = fopen("mediport_deliveries.txt", "r");
        char line[900], a[TEXT], b[TEXT], c[TEXT], d[TEXT], e[TEXT], g[TEXT];
        int id, found=0;
        appendText(ctx, cap, &used, "\n[THIS RIDER'S DELIVERY STATUS — OTP hidden]\n");
        if (f) {
            while (fgets(line,sizeof(line),f)) {
                if (sscanf(line,"%d|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^|]|%99[^\n]",&id,a,b,c,d,e,g)==7) {
                    if (equalsIgnoreCase(e, username) || equalsIgnoreCase(e,"AVAILABLE")) {
                        appendFormat(ctx,cap,&used,"Order #%d | Customer=%s | Method=%s | Status=%s | Date=%s\n",id,a,d,e,g);
                        found=1;
                    }
                }
            }
            fclose(f);
        }
        if (!found) appendText(ctx,cap,&used,"No available or assigned deliveries.\n");
        { char key3[180]; snprintf(key3, sizeof(key3), "%s|", username); appendMatchingLines(ctx, cap, &used, "mediport_rider_feedback.txt", "THIS RIDER'S FEEDBACK", key3, 0); }
    }

    if (equalsIgnoreCase(role, "admin")) {
        appendAdminOwners(ctx, cap, &used);
        appendAdminRiders(ctx, cap, &used);
        appendAdminCustomers(ctx, cap, &used);
        appendFileLines(ctx, cap, &used, FILE_ORDERS, "ALL ORDERS", NULL, NULL);
        appendFileLines(ctx, cap, &used, "mediport_medicine_requests.txt", "ALL MEDICINE REQUESTS", NULL, NULL);
        appendFileLines(ctx, cap, &used, "mediport_rider_requests.txt", "ALL PHARMACY-TO-RIDER REQUESTS (NO OTP)", NULL, NULL);
        appendAdminDeliveries(ctx, cap, &used);
        appendFileLines(ctx, cap, &used, "mediport_transactions.txt", "ALL BUSINESS TRANSACTIONS", NULL, NULL);
    }
}

static int askLlama(const char *question, const char *role, const char *username) {
    FILE *f;
    char model[100] = "qwen2.5-0.5b-instruct";
    const char *endpoint = "http://127.0.0.1:8080/v1/chat/completions";
    char cmd[2600], response[16000];
    char requestPath[1024] = "llama_request.json";
    char responsePath[1024] = "llama_response.json";
    char *context, *userPrompt;
    size_t cap = 10000;
    int rc;

#ifdef _WIN32
    /* Code::Blocks may launch the EXE with a different working directory.
       Keep the temporary API files beside Mediport.exe so curl can always
       find them, without changing where Mediport stores its normal data. */
    {
        char exePath[MAX_PATH];
        DWORD pathLen = GetModuleFileNameA(NULL, exePath, MAX_PATH);
        if (pathLen > 0 && pathLen < MAX_PATH) {
            char *slash = strrchr(exePath, '\\');
            char *forwardSlash = strrchr(exePath, '/');
            if (!slash || (forwardSlash && forwardSlash > slash)) slash = forwardSlash;
            if (slash) {
                *(slash + 1) = '\0';
                snprintf(requestPath, sizeof(requestPath), "%sllama_request.json", exePath);
                snprintf(responsePath, sizeof(responsePath), "%sllama_response.json", exePath);
            }
        }
    }
#endif

    context = (char *)calloc(cap, 1);
    userPrompt = (char *)calloc(cap + strlen(question) + 256, 1);
    if (!context || !userPrompt) { free(context); free(userPrompt); return 0; }

    /* Keep the existing role-aware Mediport data collection unchanged. */
    appendRoleContext(context, cap, role, username);

    f = fopen(requestPath, "w");
    if (!f) {
        printf("Mediport AI: cannot create request file: %s\n", requestPath);
        free(context); free(userPrompt); return 0;
    }

    fputs("{\"model\":", f);
    writeJsonString(f, model);
    fputs(",\"messages\":[{\"role\":\"system\",\"content\":", f);
    writeJsonString(f,
        "You are Mediport AI, the intelligent assistant of the Mediport Pharmacy Management System. "
        "Introduce yourself as Mediport AI when appropriate. Help users with Mediport features, medicine availability, "
        "pharmacy names and locations, prices, stock, orders, delivery status, requests and notifications. "
        "Use the supplied live Mediport data as the only source of truth for current application records. "
        "Never invent stock, prices, pharmacies, order details or delivery status. If the data is missing or unclear, say so. "
        "Respect the current user's role and discuss only records included for that role. "
        "Never reveal passwords, password hashes, API keys, customer secrets, rider OTPs or authentication credentials. "
        "Do not ask for a user's name, allergies, medical conditions or other health details unless directly necessary to answer a specific question. "
        "Do not diagnose, prescribe or replace a qualified doctor or pharmacist. "
        "Answer in the user's language (Bangla or English), clearly and concisely.");
    fputs("},{\"role\":\"user\",\"content\":", f);
    snprintf(userPrompt, cap + strlen(question) + 256,
             "CURRENT MEDIPORT DATA:\n%s\n\nUSER QUESTION:\n%s", context, question);
    writeJsonString(f, userPrompt);
    fputs("}],\"temperature\":0.2,\"max_tokens\":400}", f);
    fclose(f);
    free(context);
    free(userPrompt);

    /* Local llama.cpp OpenAI-compatible endpoint; no cloud API key is used. */
#ifdef _WIN32
    /* Use curl.exe explicitly on Windows and quote both absolute file paths. */
    snprintf(cmd, sizeof(cmd),
             "curl.exe -sS --connect-timeout 5 --max-time 180 -X POST \"%s\" "
             "-H \"Content-Type: application/json\" --data-binary \"@%s\" "
             "-o \"%s\"", endpoint, requestPath, responsePath);
#else
    snprintf(cmd, sizeof(cmd),
             "curl -sS --connect-timeout 5 --max-time 180 -X POST \"%s\" "
             "-H \"Content-Type: application/json\" --data-binary @\"%s\" "
             "-o \"%s\"", endpoint, requestPath, responsePath);
#endif
    rc = system(cmd);
    if (rc != 0) {
        printf("Mediport AI: curl request failed (system status %d).\n", rc);
        printf("Request file: %s\n", requestPath);
        return 0;
    }

    f = fopen(responsePath, "r");
    if (!f) return 0;
    { size_t n = fread(response, 1, sizeof(response) - 1, f); response[n] = '\0'; }
    fclose(f);
    {
        char *p = strstr(response, "\"content\"");
        if (!p) return 0;
        p = strchr(p, ':');
        if (!p) return 0;
        p++;
        while (*p && isspace((unsigned char)*p)) p++;
        if (*p != '\"') return 0;
        p++;
        puts("\nMediport AI response:\n");
        while (*p) {
            if (*p == '\"') break;
            if (*p == '\\' && p[1]) {
                p++;
                if (*p == 'n') putchar('\n');
                else if (*p == 't') putchar(' ');
                else if (*p == 'r') putchar('\r');
                else putchar(*p);
            } else putchar(*p);
            p++;
        }
        puts("\n");
    }
    return 1;
}

void aiAssistantAs(const char *role, const char *username) {
    char q[TEXT * 2]; int first = 1;
    while (!inputClosed) {
        if (first) { printHeader("MEDIPORT AI"); printf("Role: %s\n", role); puts("Ask about Mediport, medicines, pharmacies, orders, delivery, stock or general topics."); puts("The assistant uses current Mediport data for role-appropriate answers."); puts("Mediport AI uses the local llama.cpp server at http://127.0.0.1:8080."); }
        readLine(first ? "Your question (0 back): " : "Next question (0 for back): ", q, sizeof(q));
        first = 0;
        if (!strcmp(q,"0") || inputClosed) return;
        if (!q[0]) { puts("Question cannot be empty."); continue; }
        if (!askLlama(q, role, username)) { puts("Mediport AI could not connect to the local Llama server."); puts("Start the local server and check http://127.0.0.1:8080/health."); puts("Normal Mediport features will continue working without AI."); }
    }
}

void aiAssistant(void) {
    aiAssistantAs("guest", "");
}

