/*
 * Mediport - Pharmacy owner module
 * Responsible member: Member 2
 */
#include "pharmacy.h"
#include "features.h"
#include "md5.h"
#include <time.h>



void registerOwner(void) {
    Owner o;
    int choice;

    printHeader("PHARMACY OWNER REGISTRATION");
    if (ownerCount >= MAX_OWNERS) {
        printf("Owner registration limit reached.\n");
        pauseScreen();
        return;
    }

    readLine("Create owner username: ", o.username, sizeof(o.username));
    if (!o.username[0] || strchr(o.username, '|') || equalsIgnoreCase(o.username, "UNASSIGNED_STOCK")) {
        printf("Invalid username.\n");
        pauseScreen();
        return;
    }
    if (usernameExists(o.username, 1)) {
        printf("This owner username is already used.\n");
        pauseScreen();
        return;
    }

    showDefaultPharmacies();
    choice = readInt("Choose suggested name (1-6) or 7 for another name: ", 1, 7);
    {
        static const char *suggested[] = {"Tanshi Pharmacy","Ratul Pharmacy","Rokeya Pharmacy","Nahar Pharmacy","Moon Pharmacy","Raihan Pharmacy"};
        if (choice <= 6) strcpy(o.pharmacyName, suggested[choice - 1]);
        else readLine("Enter your pharmacy name: ", o.pharmacyName, sizeof(o.pharmacyName));
    }
    if (!o.pharmacyName[0] || strchr(o.pharmacyName, '|')) { puts("Invalid pharmacy name."); pauseScreen(); return; }
    showLocations();
    readLine("Enter pharmacy location (choose an existing name or type a new location): ", o.location, sizeof(o.location));
    if (!o.location[0] || strchr(o.location, '|')) { puts("Invalid pharmacy location."); pauseScreen(); return; }
    {
        int i;
        for (i = 0; i < ownerCount; i++) {
            if (equalsIgnoreCase(owners[i].pharmacyName, o.pharmacyName) &&
                equalsIgnoreCase(owners[i].location, o.location)) {
                printf("A pharmacy with this name already exists in this location.\n");
                pauseScreen();
                return;
            }
        }
    }

    {
        char plain[TEXT];
        readLine("Create password: ", plain, sizeof(plain));
        readLine("Create password hint: ", o.hint, sizeof(o.hint));
        /* Validate the plain password BEFORE hashing it. */
        if (!plain[0] || !o.hint[0] || strchr(plain, '|') ||
            strchr(o.hint, '|')) {
            printf("Password and hint are required. Do not use | character.\n");
            pauseScreen();
            return;
        }
        md5HashPassword(plain, o.password);
    }

    owners[ownerCount] = o;
    setbuf(stdout, NULL);
    { FILE *sf=fopen("mediport_owner_status.txt","a"); if(sf){time_t now=time(NULL);struct tm *tmv=localtime(&now);char dt[32]="";if(tmv)strftime(dt,sizeof(dt),"%d/%m/%Y %H:%M:%S",tmv);fprintf(sf,"%s|PENDING|%s\n",o.username,dt);fclose(sf);} }
    ownerCount++;
    saveOwners();
    saveInventory();

    printf("\nPharmacy registration successful!\n");
    printf("Pharmacy : %s\nLocation : %s\nOwner ID : %s\n",
           o.pharmacyName, o.location, o.username);
    pauseScreen();
}

void ownerLogin(void) {
    char user[TEXT], pass[TEXT], hint[TEXT];
    int i, ownerIndex = -1;

    printHeader("PHARMACY OWNER LOGIN");
    readLine("Owner username: ", user, sizeof(user));

    for (i = 0; i < ownerCount; i++) {
        if (equalsIgnoreCase(owners[i].username, user)) {
            ownerIndex = i;
            break;
        }
    }

    if (ownerIndex < 0) {
        printf("\nInvalid owner username.\n");
        pauseScreen();
        return;
    }

    /* Built-in sample pharmacy accounts must choose their own password
       before they can enter the owner panel. */
    if (strcmp(owners[ownerIndex].password, "!SET_PASSWORD!") == 0) {
        printLine();
        printf("First login: create your personal password.\n");
        readLine("Create your password: ", pass, sizeof(pass));
        readLine("Create password hint: ", hint, sizeof(hint));
        if (!pass[0] || !hint[0] || strchr(pass, '|') || strchr(hint, '|')) {
            printf("\nPassword and hint are required. Do not use | character.\n");
            pauseScreen();
            return;
        }
        md5HashPassword(pass, owners[ownerIndex].password);
        strcpy(owners[ownerIndex].hint, hint);
        saveOwners();
        printf("\nYour personal password has been saved.\n");
    } else {
        readLine("Password: ", pass, sizeof(pass));
        if (strlen(owners[ownerIndex].password)==32) { char h[33]; md5HashPassword(pass,h); if(strcmp(owners[ownerIndex].password,h)!=0) { printf("\nInvalid owner username or password.\n"); pauseScreen(); return; } } else if(strcmp(owners[ownerIndex].password,pass)!=0) {
            printf("\nInvalid owner username or password.\n");
            pauseScreen();
            return;
        }
    }

    if(strlen(owners[ownerIndex].password)!=32){md5HashPassword(pass,owners[ownerIndex].password);saveOwners();}
    if(!ownerAccountApproved(owners[ownerIndex].username)){printf("Your pharmacy account is awaiting Admin approval or is not approved.\n");pauseScreen();return;}
    printf("\nLogin successful!\n");
    printf("Pharmacy: %s\nLocation: %s\n",
           owners[ownerIndex].pharmacyName, owners[ownerIndex].location);
    pauseScreen();
    ownerMenu(ownerIndex);
}

void forgotPassword(void) {
    int type, i, found = 0;
    char user[TEXT], hint[TEXT];
    printHeader("ACCOUNT PASSWORD RECOVERY");
    printf("1. Customer account\n2. Pharmacy owner account\n");
    type = readInt("Account type: ", 1, 2);
    readLine("Username: ", user, sizeof(user));
    readLine("Password hint: ", hint, sizeof(hint));
    if (type == 1) {
        for (i = 0; i < customerCount; i++) {
            if (equalsIgnoreCase(customers[i].username, user)) {
                char np[TEXT]; found = 1;
                if (strcmp(customers[i].hint, hint) != 0) puts("Password hint did not match.");
                else {
                    readLine("Create new password: ", np, sizeof(np));
                    if (!np[0] || strchr(np, '|')) puts("New password cannot be empty or contain |.");
                    else { md5HashPassword(np, customers[i].password); saveCustomers(); puts("Customer password reset successful."); }
                }
                break;
            }
        }
    } else {
        for (i = 0; i < ownerCount; i++) {
            if (equalsIgnoreCase(owners[i].username, user)) {
                char np[TEXT]; found = 1;
                if (strcmp(owners[i].hint, hint) != 0) puts("Password hint did not match.");
                else {
                    readLine("Create new password: ", np, sizeof(np));
                    if (!np[0] || strchr(np, '|')) puts("New password cannot be empty or contain |.");
                    else { md5HashPassword(np, owners[i].password); saveOwners(); puts("Owner password reset successful."); }
                }
                break;
            }
        }
    }
    if (!found) puts("Account not found.");
    pauseScreen();
}

void seedDemoProductsForOwner(int ownerIndex) {
    static const char *starterNames[] = {
        "Napa", "Paracetamol", "Liglimate"
    };
    static const double starterPrices[] = {5.00, 3.50, 120.00};
    static const int starterStocks[] = {9, 12, 15};
    int i;

    for (i = 0; i < 3 && itemCount < MAX_ITEMS; i++) {
        InventoryItem it;
        it.id = nextItemId++;
        strcpy(it.ownerUsername, owners[ownerIndex].username);
        strcpy(it.pharmacyName, owners[ownerIndex].pharmacyName);
        strcpy(it.location, owners[ownerIndex].location);
        strcpy(it.itemName, starterNames[i]);
        it.price = starterPrices[i];
        it.costPrice = starterPrices[i] * 0.80;
        it.quantity = starterStocks[i];
        it.active = 1;
        inventory[itemCount++] = it;
        recordTransaction("PURCHASE", it.ownerUsername, it.itemName, it.quantity, it.costPrice, it.price);
    }
}

void showOwnerInventory(int ownerIndex) {
    int i, found = 0;

    printf("\nPHARMACY INVENTORY\n");
    printf("Pharmacy: %s | Location: %s\n",
           owners[ownerIndex].pharmacyName, owners[ownerIndex].location);
    printLine();
    printf("%-7s %-28s %-13s %-10s\n",
           "ID", "Medicine", "Price (Tk)", "Stock");
    printLine();

    for (i = 0; i < itemCount; i++) {
        if (inventory[i].active &&
            equalsIgnoreCase(inventory[i].ownerUsername,
                             owners[ownerIndex].username)) {
            printf("%-7d %-28s %-13.2f %-10d\n",
                   inventory[i].id, inventory[i].itemName,
                   inventory[i].price, inventory[i].quantity);
            found = 1;
        }
    }
    if (!found) printf("No medicine has been added yet.\n");
    printLine();
}

void addInventoryItem(int ownerIndex) {
    InventoryItem it;

    printHeader("ADD MEDICINE");
    if (itemCount >= MAX_ITEMS) {
        printf("Inventory capacity reached.\n");
        pauseScreen();
        return;
    }

    readLine("Medicine name: ", it.itemName, sizeof(it.itemName));
    if (!it.itemName[0] || strchr(it.itemName, '|')) {
        printf("Invalid medicine name.\n"); pauseScreen(); return;
    }
    { int k; for (k=0;k<itemCount;k++)
        if (inventory[k].active && equalsIgnoreCase(inventory[k].ownerUsername, owners[ownerIndex].username) && equalsIgnoreCase(inventory[k].itemName, it.itemName)) {
            printf("This medicine already exists. Use Update Medicine to add stock.\n"); pauseScreen(); return;
        }
    }
    it.id = nextItemId++;
    strcpy(it.ownerUsername, owners[ownerIndex].username);
    strcpy(it.pharmacyName, owners[ownerIndex].pharmacyName);
    strcpy(it.location, owners[ownerIndex].location);

    printf("Pharmacy: %s\nLocation: %s\n\n",
           it.pharmacyName, it.location);
    it.costPrice = readDouble("Purchase cost per unit (Tk): ", 0.01, 1000000.0);
    it.price = readDouble("Selling price per unit (Tk): ", 0.01, 1000000.0);
    it.quantity = readInt("Medicine stock quantity: ", 0, 1000000);
    recordTransaction("PURCHASE", it.ownerUsername, it.itemName, it.quantity, it.costPrice, it.price);
    it.active = 1;

    inventory[itemCount++] = it;
    saveInventory();
    printf("\nMedicine added successfully to your pharmacy.\n");
    pauseScreen();
}

void updateInventoryItem(int ownerIndex) {
    int id, idx, fieldChoice, moreChoice;

    printHeader("UPDATE MEDICINE");
    if (itemCount == 0) {
        printf("No inventory records found.\n");
        pauseScreen();
        return;
    }

    while (1) {
        showOwnerInventory(ownerIndex);
        printf("\nEnter Medicine ID to update (ID: 00 to exit).\n");
        id = readInt("Update ID: ", 0, 1000000);
        if (id == 0) break;

        idx = findItemById(id);
        if (idx < 0 ||
            !equalsIgnoreCase(inventory[idx].ownerUsername,
                              owners[ownerIndex].username)) {
            printf("This ID does not belong to your pharmacy. Try again.\n");
            continue;
        }

        printf("\nSelected Medicine: %s (ID: %d)\n",
               inventory[idx].itemName, inventory[idx].id);
        printf("1. Update price\n");
        printf("2. Update stock\n");
        printf("3. Update both price and stock\n");
        printf("0. Cancel this update\n");
        fieldChoice = readInt("Select update option: ", 0, 3);

        if (fieldChoice == 0) {
            printf("Update cancelled for this medicine.\n");
        } else {
            { int oldStock = inventory[idx].quantity;
            if (fieldChoice == 1 || fieldChoice == 3) {
                inventory[idx].costPrice = readDouble("Enter purchase cost per unit (Tk): ", 0.01, 1000000.0);
                inventory[idx].price = readDouble("Enter selling price per unit (Tk): ", 0.01, 1000000.0);
            }
            if (fieldChoice == 2 || fieldChoice == 3)
                inventory[idx].quantity = readInt("Enter new stock quantity: ", 0, 1000000);
            if (inventory[idx].quantity != oldStock)
                recordTransaction("ADJUST", inventory[idx].ownerUsername, inventory[idx].itemName,
                                  inventory[idx].quantity - oldStock, inventory[idx].costPrice, inventory[idx].price);
            }
            saveInventory();
            printf("Medicine ID %d updated successfully.\n", id);
        }

        printf("\nFor more updates, enter 01.\n");
        printf("To exit update section, enter 00.\n");
        moreChoice = readInt("Your choice: ", 0, 1);
        if (moreChoice == 0) break;
        printHeader("UPDATE NEXT MEDICINE");
    }

    printf("\nUpdate section closed.\n");
    pauseScreen();
}

void deleteInventoryItem(int ownerIndex) {
    int id, idx;

    printHeader("DELETE MEDICINE");
    showOwnerInventory(ownerIndex);
    id = readInt("Enter Medicine ID to delete (00 to cancel): ", 0, 1000000);
    if (id == 0) return;

    idx = findItemById(id);
    if (idx < 0 ||
        !equalsIgnoreCase(inventory[idx].ownerUsername,
                          owners[ownerIndex].username)) {
        printf("Medicine not found in your own pharmacy.\n");
        pauseScreen();
        return;
    }

    if (inventory[idx].quantity > 0)
        recordTransaction("ADJUST", inventory[idx].ownerUsername, inventory[idx].itemName,
                          -inventory[idx].quantity, inventory[idx].costPrice, inventory[idx].price);
    inventory[idx].active = 0;
    saveInventory();
    printf("Medicine deleted successfully.\n");
    pauseScreen();
}

void showOwnerOrders(int ownerIndex) {
    FILE *fp = fopen(FILE_ORDERS, "r");
    char line[900], key[TEXT + 20];
    int found = 0;

    printHeader("CUSTOMER ORDERS FOR YOUR PHARMACY");
    printf("Pharmacy: %s\nLocation: %s\n",
           owners[ownerIndex].pharmacyName, owners[ownerIndex].location);
    printLine();

    if (!fp) {
        printf("No customer orders found.\n");
        pauseScreen();
        return;
    }

    /* Exact delimiter after username prevents partial username matches. */
    snprintf(key, sizeof(key), "Owner=%s |", owners[ownerIndex].username);

    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, key)) {
            printf("%s", line);
            found = 1;
        }
    }
    fclose(fp);

    if (!found)
        printf("No customer orders have been placed for this pharmacy yet.\n");
    pauseScreen();
}

void ownerMenu(int ownerIndex) {
    int choice;

    while (1) {
        printHeader("PHARMACY OWNER PANEL");
        printf("Owner username : %s\n", owners[ownerIndex].username);
        printf("Pharmacy        : %s\n", owners[ownerIndex].pharmacyName);
        printf("Location        : %s\n\n", owners[ownerIndex].location);

        printf("1. View my medicine inventory\n");
        printf("2. Add medicine\n");
        printf("3. Update medicine price / stock\n");
        printf("4. Delete medicine\n");
        printf("5. View my pharmacy customer orders\n");
        printf("6. Customer medicine requests\n");
        printf("7. Sales / cost / profit report\n");
        printf("8. My notifications\n");
        printf("9. Llama AI Assistant\n");
        printf("10. Send delivery request to eligible riders\n");
        printf("11. View delivery assignment / rider status\n");
        printf("0. Logout\n");

        choice = readInt("\nEnter choice: ", 0, 11);

        switch (choice) {
            case 1:
                printHeader("MY PHARMACY INVENTORY");
                showOwnerInventory(ownerIndex);
                pauseScreen();
                break;
            case 2: addInventoryItem(ownerIndex); break;
            case 3: updateInventoryItem(ownerIndex); break;
            case 4: deleteInventoryItem(ownerIndex); break;
            case 5: showOwnerOrders(ownerIndex); break;
            case 6: ownerMedicineRequests(ownerIndex); break;
            case 7: ownerBusinessReports(ownerIndex); break;
            case 8: ownerNotifications(ownerIndex); break;
            case 9: aiAssistant(); break;
            case 10: ownerSendDeliveryRequests(ownerIndex); break;
            case 11: ownerDeliveryStatus(ownerIndex); break;
            case 0:
                printf("Owner logged out successfully.\n");
                return;
        }
    }
}

void ownerPanel(void) {
    int choice;
    while (1) {
        printHeader("PHARMACY OWNER ACCESS");
        printf("1. Pharmacy Owner Registration\n");
        printf("2. Pharmacy Owner Login\n");
        printf("3. Forgot Owner Password\n");
        printf("0. Back to main page\n");
        choice = readInt("\nEnter choice: ", 0, 3);

        switch (choice) {
            case 1: registerOwner(); break;
            case 2: ownerLogin(); break;
            case 3: forgotPassword(); break;
            case 0: return;
        }
    }
}

#define REQUEST_FILE "mediport_medicine_requests.txt"
#define NOTICE_FILE "mediport_notifications.txt"
#define LEDGER_FILE "mediport_transactions.txt"
static void notifyUser(const char *user,const char *message) { FILE *f=fopen(NOTICE_FILE,"a"); if(f){fprintf(f,"%s|%s|0\n",user,message);fclose(f);} }

void ownerMedicineRequests(int ownerIndex) {
    FILE *f = fopen(REQUEST_FILE, "r");
    char line[500], customer[TEXT], owner[TEXT], medicine[TEXT], status[24];
    int id, qty, found = 0, choice;
    printHeader("CUSTOMER MEDICINE REQUESTS");
    if (!f) { puts("No requests yet."); pauseScreen(); return; }
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "%d|%99[^|]|%99[^|]|%99[^|]|%d|%23[^\n]", &id, customer, owner, medicine, &qty, status) == 6 &&
            equalsIgnoreCase(owner, owners[ownerIndex].username)) {
            printf("Request #%d | Customer: %s | %s | Qty: %d | Status: %s\n", id, customer, medicine, qty, status);
            found = 1;
        }
    }
    fclose(f);
    if (!found) { puts("No requests for your pharmacy."); pauseScreen(); return; }
    choice = readInt("Enter request ID to process (0 back): ", 0, 1000000);
    if (!choice) return;
    {
        FILE *in = fopen(REQUEST_FILE, "r");
        FILE *out = fopen("mediport_requests.tmp", "w");
        int done = 0;
        if (!in || !out) { if (in) fclose(in); if (out) fclose(out); puts("File error."); pauseScreen(); return; }
        while (fgets(line, sizeof(line), in)) {
            int requestId, requestQty;
            char cu[TEXT], ow[TEXT], med[TEXT], st[24];
            if (sscanf(line, "%d|%99[^|]|%99[^|]|%99[^|]|%d|%23[^\n]", &requestId, cu, ow, med, &requestQty, st) == 6 &&
                requestId == choice && equalsIgnoreCase(ow, owners[ownerIndex].username) && !strcmp(st, "PENDING")) {
                int action = readInt("1. Accept  2. Reject: ", 1, 2);
                if (action == 1) {
                    double unitCost = readDouble("Purchase cost per unit (Tk): ", 0.01, 1000000.0);
                    double sellPrice = readDouble("Selling price per unit (Tk): ", 0.01, 1000000.0);
                    int ix = -1, k;
                    for (k = 0; k < itemCount; k++)
                        if (inventory[k].active && equalsIgnoreCase(inventory[k].ownerUsername, ow) && equalsIgnoreCase(inventory[k].itemName, med)) { ix = k; break; }
                    if (ix >= 0) {
                        inventory[ix].quantity += requestQty;
                        inventory[ix].costPrice = unitCost;
                        inventory[ix].price = sellPrice;
                    } else if (itemCount < MAX_ITEMS) {
                        InventoryItem it;
                        it.id = nextItemId++;
                        strcpy(it.ownerUsername, ow);
                        strcpy(it.pharmacyName, owners[ownerIndex].pharmacyName);
                        strcpy(it.location, owners[ownerIndex].location);
                        strcpy(it.itemName, med);
                        it.price = sellPrice;
                        it.costPrice = unitCost;
                        it.quantity = requestQty;
                        it.active = 1;
                        inventory[itemCount++] = it;
                    } else {
                        puts("Inventory capacity reached. Request was not accepted.");
                        fputs(line, out);
                        continue;
                    }
                    saveInventory();
                    recordTransaction("PURCHASE", ow, med, requestQty, unitCost, sellPrice);
                    fprintf(out, "%d|%s|%s|%s|%d|ACCEPTED\n", requestId, cu, ow, med, requestQty);
                    { char msg[350]; snprintf(msg, sizeof(msg), "Your request #%d for %.70s was accepted. It is now available at the pharmacy. Check stock in Mediport.", requestId, med); notifyUser(cu, msg); }
                } else {
                    fprintf(out, "%d|%s|%s|%s|%d|REJECTED\n", requestId, cu, ow, med, requestQty);
                    { char msg[180]; snprintf(msg, sizeof(msg), "Your request #%d for %.70s was rejected by the pharmacy.", requestId, med); notifyUser(cu, msg); }
                }
                done = 1;
            } else fputs(line, out);
        }
        fclose(in); fclose(out);
        remove(REQUEST_FILE); rename("mediport_requests.tmp", REQUEST_FILE);
        if (!done) puts("Pending request ID not found."); else puts("Request updated.");
    }
    pauseScreen();
}


static int dateNumber(const char *s) {
    int d=0,m=0,y=0;
    struct tm t;
    if(sscanf(s,"%d/%d/%d",&d,&m,&y)!=3 || d<1 || d>31 || m<1 || m>12 || y<2000 || y>2100) return 0;
    memset(&t,0,sizeof(t)); t.tm_mday=d; t.tm_mon=m-1; t.tm_year=y-1900; t.tm_isdst=-1;
    if(mktime(&t)==(time_t)-1 || t.tm_mday!=d || t.tm_mon!=m-1 || t.tm_year!=y-1900) return 0;
    return y*10000+m*100+d;
}
void ownerBusinessReports(int ownerIndex){
    FILE *f; char date[32],type[20],owner[TEXT],med[TEXT],startText[32],endText[32];
    int qty,mode,from=0,to=99999999,today; double cost,price,totalCost=0,totalSales=0,totalPurchases=0;
    time_t now=time(NULL); struct tm *tmv=localtime(&now); char todayText[32];
    if(tmv) strftime(todayText,sizeof(todayText),"%d/%m/%Y",tmv); else strcpy(todayText,"01/01/2026");
    today=dateNumber(todayText);
    printHeader("BUSINESS & STOCK REPORT");
    puts("1. All transaction history\n2. Daily report (today)\n3. Monthly report (current month)\n4. Last N days\n5. Custom date range (DD/MM/YYYY)");
    mode=readInt("Select report: ",1,5);
    if(mode==2){from=today;to=today;}
    else if(mode==3){from=(today/100)*100+1;to=from+99;}
    else if(mode==4){int n=readInt("Number of days: ",1,3650);struct tm tcopy;if(tmv){tcopy=*tmv;tcopy.tm_mday-=n-1;mktime(&tcopy);{char first[32];strftime(first,sizeof(first),"%d/%m/%Y",&tcopy);from=dateNumber(first);}}to=today;}
    else if(mode==5){readLine("Start date (DD/MM/YYYY): ",startText,sizeof(startText));readLine("End date (DD/MM/YYYY): ",endText,sizeof(endText));from=dateNumber(startText);to=dateNumber(endText);if(!from||!to||from>to){puts("Invalid date range.");pauseScreen();return;}}
    f=fopen(LEDGER_FILE,"r");
    puts("\nDATE       TYPE      MEDICINE                  QTY   COST(Tk)   SALES(Tk)");
    if(f){while(fscanf(f,"%31[^|]|%19[^|]|%99[^|]|%99[^|]|%d|%lf|%lf\n",date,type,owner,med,&qty,&cost,&price)==7){int dn=dateNumber(date);if(!equalsIgnoreCase(owner,owners[ownerIndex].username)||dn<from||dn>to)continue;printf("%-10s %-9s %-24.24s %-5d %-10.2f %-10.2f\n",date,type,med,qty,cost*qty,price*qty);if(!strcmp(type,"SALE")){totalCost+=cost*qty;totalSales+=price*qty;}else if(!strcmp(type,"PURCHASE"))totalPurchases+=cost*qty;}fclose(f);}else puts("No transaction history yet.");
    printf("\nPurchase value: Tk %.2f\nSales value: Tk %.2f\nCost of sold goods: Tk %.2f\nGross profit: Tk %.2f\n",totalPurchases,totalSales,totalCost,totalSales-totalCost);
    if(totalSales>0)printf("Gross margin: %.2f%%\n",(totalSales-totalCost)*100.0/totalSales);
    puts("\nSTOCK VALUATION AT SELECTED PERIOD END");
    {int i;double stockValue=0;for(i=0;i<itemCount;i++)if(inventory[i].active&&equalsIgnoreCase(inventory[i].ownerUsername,owners[ownerIndex].username)){FILE*lf=fopen(LEDGER_FILE,"r");char ld[32],lt[20],lo[TEXT],lm[TEXT];int lq,historicalQty=0;double lc,lp;if(lf){while(fscanf(lf,"%31[^|]|%19[^|]|%99[^|]|%99[^|]|%d|%lf|%lf\n",ld,lt,lo,lm,&lq,&lc,&lp)==7){if(equalsIgnoreCase(lo,owners[ownerIndex].username)&&equalsIgnoreCase(lm,inventory[i].itemName)&&dateNumber(ld)<=to){if(!strcmp(lt,"OPENING")||!strcmp(lt,"PURCHASE")||!strcmp(lt,"ADJUST"))historicalQty+=lq;else if(!strcmp(lt,"SALE"))historicalQty-=lq;}}fclose(lf);} {double v=inventory[i].costPrice*historicalQty;printf("%-24.24s Qty:%-6d Cost/unit:Tk %-8.2f Value:Tk %-10.2f %s\n",inventory[i].itemName,historicalQty,inventory[i].costPrice,v,historicalQty<=5?"LOW STOCK":"");stockValue+=v;}}printf("Total stock cost value at period end: Tk %.2f\n",stockValue);}
    pauseScreen();
}

void ownerNotifications(int ownerIndex) {
    FILE *f = fopen(NOTICE_FILE, "r"); char line[500], user[TEXT], message[350], flag[8]; int found = 0;
    printHeader("PHARMACY OWNER NOTIFICATIONS");
    if (f) { while (fgets(line, sizeof(line), f)) if (sscanf(line, "%99[^|]|%349[^|]|%7[^\n]", user, message, flag) == 3 && equalsIgnoreCase(user, owners[ownerIndex].username)) { puts(message); found = 1; } fclose(f); }
    if (!found) puts("No notifications yet.");
    pauseScreen();
}
