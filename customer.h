#ifndef MEDIPORT_CUSTOMER_H
#define MEDIPORT_CUSTOMER_H

#include "system.h"

/* Customer module functions */
void registerCustomer(void);
void customerLogin(void);
void searchPharmacyByLocation(void);
void searchProductsInPharmacy(int ownerIndex);
void searchMedicineDirectly(void);
void binaryTreeSearchMedicine(void);
void clearCart(void);
void addToCartFromSearch(int ownerIndex);
void viewCart(void);
void removeFromCart(void);
void checkout(void);
void showCustomerOrders(void);
void customerMenu(void);
void customerPanel(void);

#endif /* MEDIPORT_CUSTOMER_H */
