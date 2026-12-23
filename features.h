#ifndef MEDIPORT_FEATURES_H
#define MEDIPORT_FEATURES_H
void riderPanel(void);
void adminPanel(void);
void customerMedicineRequest(void);
void ownerMedicineRequests(int ownerIndex);
void customerNotifications(void);
void customerRateRider(void);
void customerMyMedicineRequests(void);
void ownerNotifications(int ownerIndex);
void ownerBusinessReports(int ownerIndex);
void createDeliveryRequest(int orderId, const char *customer, const char *owner, const char *method, char otpOut[7]);
void ownerSendDeliveryRequests(int ownerIndex);
void ownerDeliveryStatus(int ownerIndex);
void customerOrderOtpNotice(int orderId, const char *otp);
void aiAssistant(void);
void aiAssistantAs(const char *role, const char *username);
void initializeStockLedger(void);
void recordTransaction(const char *type, const char *owner, const char *medicine, int qty, double unitCost, double unitPrice);
#endif
