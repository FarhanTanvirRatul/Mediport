#ifndef MEDIPORT_PHARMACY_H
#define MEDIPORT_PHARMACY_H

#include "system.h"

/* Pharmacy-owner module functions */
void registerOwner(void);
void ownerLogin(void);
void forgotPassword(void);
void seedDemoProductsForOwner(int ownerIndex);
void showOwnerInventory(int ownerIndex);
void addInventoryItem(int ownerIndex);
void updateInventoryItem(int ownerIndex);
void deleteInventoryItem(int ownerIndex);
void showOwnerOrders(int ownerIndex);
void ownerMenu(int ownerIndex);
void ownerPanel(void);

#endif /* MEDIPORT_PHARMACY_H */
