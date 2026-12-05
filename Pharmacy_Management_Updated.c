
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define MAX 500
#define FILE_NAME "medicines.dat"
#define SALES_FILE "sales.dat"

typedef struct {
    int id;
    char name[60];
    char company[60];
    float price;
    int quantity;
    char expiry[15];
} Medicine;

typedef struct {
    int medicineID;
    char medicineName[60];
    char customer[60];
    int quantity;
    float price;
    float total;
    time_t saleDate;
} Sale;

Medicine medicines[MAX];
int count = 0;

/* ================= INPUT FUNCTIONS ================= */

void readLine(char *buffer, int size)
{
    if (fgets(buffer, size, stdin)) {
        buffer[strcspn(buffer, "\n")] = '\0';
    }
}

int readInt(char *message)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        printf("%s", message);
        readLine(line, sizeof(line));

        if (sscanf(line, "%d %c", &value, &extra) == 1)
            return value;

        printf("Invalid input! Enter a valid number.\n");
    }
}

float readFloat(char *message)
{
    char line[100];
    float value;
    char extra;

    while (1) {
        printf("%s", message);
        readLine(line, sizeof(line));

        if (sscanf(line, "%f %c", &value, &extra) == 1 &&
            value >= 0)
            return value;

        printf("Invalid amount! Enter a non-negative number.\n");
    }
}

/* ================= DATE FUNCTIONS ================= */

int isValidDate(const char *date, struct tm *result)
{
    int day, month, year;
    char extra;

    if (sscanf(date, "%d/%d/%d%c",
               &day, &month, &year, &extra) != 3)
        return 0;

    if (year < 1900 || month < 1 || month > 12 ||
        day < 1 || day > 31)
        return 0;

    struct tm temp = {0};

    temp.tm_mday = day;
    temp.tm_mon = month - 1;
    temp.tm_year = year - 1900;
    temp.tm_hour = 0;
    temp.tm_isdst = -1;

    time_t t = mktime(&temp);

    if (t == (time_t)-1)
        return 0;

    struct tm *check = localtime(&t);

    if (check == NULL ||
        check->tm_mday != day ||
        check->tm_mon != month - 1 ||
        check->tm_year != year - 1900)
        return 0;

    *result = temp;
    return 1;
}

int getExpiryStatus(const char *date)
{
    struct tm expiry;

    if (!isValidDate(date, &expiry))
        return -2;

    time_t now = time(NULL);
    struct tm *todayPtr = localtime(&now);

    if (todayPtr == NULL)
        return -2;

    struct tm today = *todayPtr;

    today.tm_hour = 0;
    today.tm_min = 0;
    today.tm_sec = 0;
    today.tm_isdst = -1;

    expiry.tm_hour = 0;
    expiry.tm_min = 0;
    expiry.tm_sec = 0;
    expiry.tm_isdst = -1;

    time_t todayTime = mktime(&today);
    time_t expiryTime = mktime(&expiry);

    return (int)(difftime(expiryTime, todayTime) / 86400.0);
}

void readExpiry(char *date)
{
    struct tm temp;

    while (1) {
        printf("Expiry date (DD/MM/YYYY): ");
        readLine(date, 15);

        if (isValidDate(date, &temp))
            break;

        printf("Invalid date! Example: 25/12/2027\n");
    }
}

/* ================= FILE HANDLING ================= */

int saveData()
{
    FILE *fp = fopen(FILE_NAME, "wb");

    if (fp == NULL) {
        printf("Error saving medicine records!\n");
        return 0;
    }

    int success = 1;

    if (fwrite(&count, sizeof(int), 1, fp) != 1)
        success = 0;

    if (success &&
        fwrite(medicines, sizeof(Medicine), count, fp) !=
        (size_t)count)
        success = 0;

    if (fclose(fp) != 0)
        success = 0;

    if (!success)
        printf("Error writing inventory file!\n");

    return success;
}

void loadData()
{
    FILE *fp = fopen(FILE_NAME, "rb");

    if (fp == NULL)
        return;

    int storedCount;

    if (fread(&storedCount, sizeof(int), 1, fp) != 1 ||
        storedCount < 0 || storedCount > MAX) {
        printf("Invalid inventory file!\n");
        fclose(fp);
        return;
    }

    if (fread(medicines, sizeof(Medicine),
              storedCount, fp) != (size_t)storedCount) {
        printf("Could not read inventory records!\n");
        count = 0;
    }
    else {
        count = storedCount;
    }

    fclose(fp);
}

int saveSaleHistory(Sale sales[], int items)
{
    FILE *fp = fopen(SALES_FILE, "ab");

    if (fp == NULL) {
        printf("Unable to open sales history file!\n");
        return 0;
    }

    int success =
        fwrite(sales, sizeof(Sale), items, fp) == (size_t)items;

    if (fclose(fp) != 0)
        success = 0;

    return success;
}

/* ================= SEARCH FUNCTIONS ================= */

int containsIgnoreCase(const char *name, const char *search)
{
    char a[120], b[120];

    snprintf(a, sizeof(a), "%s", name);
    snprintf(b, sizeof(b), "%s", search);

    for (int i = 0; a[i]; i++)
        a[i] = (char)tolower((unsigned char)a[i]);

    for (int i = 0; b[i]; i++)
        b[i] = (char)tolower((unsigned char)b[i]);

    return strstr(a, b) != NULL;
}

void displayMedicine(int index)
{
    printf("\n========================================\n");
    printf("Medicine ID : %d\n", medicines[index].id);
    printf("Name        : %s\n", medicines[index].name);
    printf("Company     : %s\n", medicines[index].company);
    printf("Price       : Rs. %.2f\n", medicines[index].price);
    printf("Stock       : %d\n", medicines[index].quantity);
    printf("Expiry      : %s\n", medicines[index].expiry);

    int days = getExpiryStatus(medicines[index].expiry);

    if (days == -2)
        printf("Status      : Invalid expiry date\n");
    else if (days < 0)
        printf("Status      : EXPIRED\n");
    else if (days == 0)
        printf("Status      : EXPIRES TODAY\n");
    else if (days <= 30)
        printf("Status      : Expires within %d days\n", days);
    else
        printf("Status      : Valid\n");

    printf("========================================\n");
}

/* Displays the selected medicine in a horizontal table for billing. */
void displayMedicineHorizontal(int index)
{
    int days = getExpiryStatus(medicines[index].expiry);
    char status[40];

    if (days == -2)
        snprintf(status, sizeof(status), "Invalid date");
    else if (days < 0)
        snprintf(status, sizeof(status), "EXPIRED");
    else if (days == 0)
        snprintf(status, sizeof(status), "Expires today");
    else if (days <= 30)
        snprintf(status, sizeof(status), "Expires in %d days", days);
    else
        snprintf(status, sizeof(status), "Valid");

    printf("\n+------+----------------------+------------------+------------+--------+------------+----------------------+\n");
    printf("| %-4s | %-20s | %-16s | %-10s | %-6s | %-10s | %-20s |\n",
           "ID", "Medicine", "Company", "Price(Rs)", "Stock", "Expiry", "Status");
    printf("+------+----------------------+------------------+------------+--------+------------+----------------------+\n");
    printf("| %-4d | %-20.20s | %-16.16s | %10.2f | %6d | %-10.10s | %-20.20s |\n",
           medicines[index].id,
           medicines[index].name,
           medicines[index].company,
           medicines[index].price,
           medicines[index].quantity,
           medicines[index].expiry,
           status);
    printf("+------+----------------------+------------------+------------+--------+------------+----------------------+\n");
}

/* Shows all matching medicine names and details */

int getSuggestions(char *search, int matches[])
{
    int found = 0;

    printf("\n========== MATCHING MEDICINES ==========\n");

    /* If input is a number, search by exact medicine ID first */

    char *end;
    long id = strtol(search, &end, 10);

    if (end != search && *end == '\0') {
        for (int i = 0; i < count; i++) {
            if (medicines[i].id == id) {
                matches[found++] = i;
                break;
            }
        }
    }

    if (found > 0) {
        printf("\n1. %s (ID: %d)\n",
               medicines[matches[0]].name,
               medicines[matches[0]].id);

        return found;
    }

    for (int i = 0; i < count; i++) {

        if (containsIgnoreCase(medicines[i].name, search)) {

            matches[found] = i;

            printf("\n%d. Medicine: %s\n",
                   found + 1, medicines[i].name);

            printf("   ID      : %d\n", medicines[i].id);
            printf("   Company : %s\n", medicines[i].company);
            printf("   Price   : Rs. %.2f\n", medicines[i].price);
            printf("   Stock   : %d\n", medicines[i].quantity);
            printf("   Expiry  : %s\n", medicines[i].expiry);

            found++;
        }
    }

    if (found == 0) {
        printf("No matching medicines found!\n");
    }
    else {
        printf("\n%d matching medicine(s) found!\n", found);
    }

    return found;
}

int selectMedicine()
{
    char search[60];
    int matches[MAX];

    printf("\nEnter medicine name, matching word or ID: ");
    readLine(search, sizeof(search));

    if (strlen(search) == 0) {
        printf("Search cannot be empty!\n");
        return -1;
    }

    int found = getSuggestions(search, matches);

    if (found == 0)
        return -1;

    int choice = readInt("\nSelect medicine number (0 to cancel): ");

    if (choice == 0)
        return -1;

    if (choice < 1 || choice > found) {
        printf("Invalid selection!\n");
        return -1;
    }

    return matches[choice - 1];
}

/* ================= ADD MEDICINE ================= */

int getNextID()
{
    int maxID = 0;

    for (int i = 0; i < count; i++) {
        if (medicines[i].id > maxID)
            maxID = medicines[i].id;
    }

    return maxID + 1;
}

void addMedicine()
{
    if (count >= MAX) {
        printf("Medicine storage is full!\n");
        return;
    }

    Medicine m = {0};

    printf("\n========== ADD MEDICINE ==========\n");

    m.id = getNextID();

    printf("Generated Medicine ID: %d\n", m.id);

    printf("Medicine name: ");
    readLine(m.name, sizeof(m.name));

    if (strlen(m.name) == 0) {
        printf("Medicine name cannot be empty!\n");
        return;
    }

    printf("Company name: ");
    readLine(m.company, sizeof(m.company));

    m.price = readFloat("Medicine price: Rs. ");

    m.quantity = readInt("Enter stock quantity: ");

    if (m.quantity < 0) {
        printf("Quantity cannot be negative!\n");
        return;
    }

    readExpiry(m.expiry);

    medicines[count] = m;
    count++;

    if (!saveData()) {
        count--;
        return;
    }

    printf("\nMedicine added successfully!\n");
    displayMedicine(count - 1);
}

/* ================= SEARCH MEDICINE ================= */

void searchMedicine()
{
    printf("\n========== SEARCH MEDICINE ==========\n");

    int index = selectMedicine();

    if (index != -1)
        displayMedicine(index);
}

/* ================= DISPLAY ALL ================= */

void displayAll()
{
    printf("\n========== MEDICINE INVENTORY ==========\n");

    if (count == 0) {
        printf("No medicines available!\n");
        return;
    }

    printf("%-5s %-23s %-15s %-10s %-8s %-12s\n",
           "ID", "NAME", "COMPANY", "PRICE", "STOCK", "EXPIRY");

    printf("--------------------------------------------------------------------------\n");

    for (int i = 0; i < count; i++) {
        printf("%-5d %-23.23s %-15.15s %-10.2f %-8d %-12s\n",
               medicines[i].id,
               medicines[i].name,
               medicines[i].company,
               medicines[i].price,
               medicines[i].quantity,
               medicines[i].expiry);
    }
}

/* ================= UPDATE MEDICINE ================= */

void updateMedicine()
{
    printf("\n========== UPDATE MEDICINE ==========\n");

    int index = selectMedicine();

    if (index == -1)
        return;

    Medicine oldMedicine = medicines[index];

    displayMedicine(index);

    printf("\n1. Update Name\n");
    printf("2. Update Company\n");
    printf("3. Update Price\n");
    printf("4. Update Stock\n");
    printf("5. Update Expiry Date\n");

    int choice = readInt("Enter choice: ");

    switch (choice) {
        case 1:
            printf("Enter new name: ");
            readLine(medicines[index].name,
                     sizeof(medicines[index].name));

            if (strlen(medicines[index].name) == 0) {
                printf("Name cannot be empty!\n");
                medicines[index] = oldMedicine;
                return;
            }
            break;

        case 2:
            printf("Enter new company: ");
            readLine(medicines[index].company,
                     sizeof(medicines[index].company));
            break;

        case 3:
            medicines[index].price =
                readFloat("Enter new price: Rs. ");
            break;

        case 4:
            medicines[index].quantity =
                readInt("Enter new stock quantity: ");

            if (medicines[index].quantity < 0) {
                printf("Invalid quantity!\n");
                medicines[index] = oldMedicine;
                return;
            }
            break;

        case 5:
            readExpiry(medicines[index].expiry);
            break;

        default:
            printf("Invalid choice!\n");
            return;
    }

    if (!saveData()) {
        medicines[index] = oldMedicine;
        return;
    }

    printf("\nMedicine updated successfully!\n");
    displayMedicine(index);
}

/* ================= DELETE MEDICINE ================= */

void deleteMedicine()
{
    printf("\n========== DELETE MEDICINE ==========\n");

    int index = selectMedicine();

    if (index == -1)
        return;

    displayMedicine(index);

    printf("\n1. Yes, delete\n");
    printf("2. No, cancel\n");

    int choice = readInt("Enter choice: ");

    if (choice != 1) {
        printf("Deletion cancelled.\n");
        return;
    }

    Medicine backup[MAX];
    int oldCount = count;

    memcpy(backup, medicines, sizeof(medicines));

    for (int i = index; i < count - 1; i++)
        medicines[i] = medicines[i + 1];

    count--;

    if (!saveData()) {
        memcpy(medicines, backup, sizeof(medicines));
        count = oldCount;
        printf("Deletion could not be saved.\n");
        return;
    }

    printf("Medicine deleted successfully!\n");
}

/* ================= EXPIRY REPORT ================= */

void checkExpiry()
{
    printf("\n========== EXPIRY REPORT ==========\n");

    if (count == 0) {
        printf("No medicines available!\n");
        return;
    }

    for (int i = 0; i < count; i++) {

        int days = getExpiryStatus(medicines[i].expiry);

        printf("\n%-25s : ", medicines[i].name);

        if (days == -2)
            printf("Invalid expiry date!\n");
        else if (days < 0)
            printf("EXPIRED!\n");
        else if (days == 0)
            printf("EXPIRES TODAY!\n");
        else if (days <= 30)
            printf("WARNING! Expires in %d days.\n", days);
        else
            printf("Valid (%d days remaining).\n", days);
    }
}

/* ================= INVENTORY VALUE ================= */

void inventoryValue()
{
    double total = 0;

    printf("\n========== INVENTORY VALUE ==========\n");

    for (int i = 0; i < count; i++) {
        double value =
            medicines[i].price * medicines[i].quantity;

        total += value;

        printf("%-25s Stock: %-6d Value: Rs. %.2f\n",
               medicines[i].name,
               medicines[i].quantity,
               value);
    }

    printf("------------------------------------------\n");
    printf("TOTAL INVENTORY VALUE: Rs. %.2f\n", total);
}

/* ================= GENERATE BILL ================= */

void generateBill()
{
    printf("\n========== CUSTOMER BILL ==========" );

    if (count == 0) {
        printf("\nNo medicines available!\n");
        return;
    }

    /* Search and select medicines FIRST. */
    int billItems[MAX];
    int billQty[MAX];
    int items = 0;

    while (1) {
        printf("\n\n1. Search and add medicine to bill\n");
        printf("2. Finish and generate bill\n");
        printf("3. Cancel bill\n");

        int option = readInt("Enter choice: ");

        if (option == 2)
            break;

        if (option == 3) {
            printf("Bill cancelled. Stock unchanged.\n");
            return;
        }

        if (option != 1) {
            printf("Invalid choice!\n");
            continue;
        }

        /* This displays all medicines matching the entered word, e.g. dolo. */
        int index = selectMedicine();
        if (index == -1)
            continue;

        displayMedicineHorizontal(index);

        int days = getExpiryStatus(medicines[index].expiry);
        if (days == -2) {
            printf("Cannot sell! Invalid expiry date.\n");
            continue;
        }
        if (days < 0) {
            printf("Cannot sell this medicine! It is expired.\n");
            continue;
        }
        if (medicines[index].quantity <= 0) {
            printf("Medicine is out of stock!\n");
            continue;
        }

        int already = 0;
        int position = -1;
        for (int i = 0; i < items; i++) {
            if (billItems[i] == index) {
                already = billQty[i];
                position = i;
                break;
            }
        }

        int available = medicines[index].quantity - already;
        printf("Available stock: %d\n", available);

        int qty = readInt("Enter required quantity: ");
        if (qty <= 0) {
            printf("Quantity must be greater than zero!\n");
            continue;
        }
        if (qty > available) {
            printf("Insufficient stock! Available: %d\n", available);
            continue;
        }

        if (position >= 0)
            billQty[position] += qty;
        else {
            billItems[items] = index;
            billQty[items] = qty;
            items++;
        }
        printf("Medicine added to bill successfully!\n");
    }

    if (items == 0) {
        printf("No items added. Bill cancelled.\n");
        return;
    }

    char customer[60];
    printf("\nEnter customer name: ");
    readLine(customer, sizeof(customer));
    if (strlen(customer) == 0) {
        printf("Customer name cannot be empty! Bill cancelled. Stock unchanged.\n");
        return;
    }

    /* Prepare sales records. */
    Sale sales[MAX];
    float billTotal = 0.0f;
    time_t now = time(NULL);

    for (int i = 0; i < items; i++) {
        int index = billItems[i];
        sales[i].medicineID = medicines[index].id;
        strcpy(sales[i].medicineName, medicines[index].name);
        strcpy(sales[i].customer, customer);
        sales[i].quantity = billQty[i];
        sales[i].price = medicines[index].price;
        sales[i].total = medicines[index].price * billQty[i];
        sales[i].saleDate = now;
        billTotal += sales[i].total;
    }

    /* Deduct stock, then save. Restore it if either save operation fails. */
    for (int i = 0; i < items; i++)
        medicines[billItems[i]].quantity -= billQty[i];

    if (!saveData()) {
        for (int i = 0; i < items; i++)
            medicines[billItems[i]].quantity += billQty[i];
        saveData();
        printf("\nBilling failed! Stock has been restored.\n");
        return;
    }

    if (!saveSaleHistory(sales, items)) {
        for (int i = 0; i < items; i++)
            medicines[billItems[i]].quantity += billQty[i];
        saveData();
        printf("\nSales history could not be saved.\n");
        printf("Stock has been restored. Please retry billing.\n");
        return;
    }

    /* Print the bill in the requested receipt format. */
    printf("\n\n====================================================\n");
    printf("                   PHARMACY BILL\n");
    printf("====================================================\n");
    printf("Customer: %s\n", customer);
    printf("Date: %s", ctime(&now));
    printf("----------------------------------------------------\n");
    printf("%-22s %-6s %-10s %-10s\n", "Medicine", "Qty", "Price", "Total");

    for (int i = 0; i < items; i++) {
        printf("%-22.22s %-6d %-10.2f %-10.2f\n",
               sales[i].medicineName, sales[i].quantity,
               sales[i].price, sales[i].total);
    }

    printf("----------------------------------------------------\n");
    printf("GRAND TOTAL: Rs. %.2f\n", billTotal);
    printf("====================================================\n");
    printf("             THANK YOU! VISIT AGAIN!\n");
    printf("\nBill generated successfully!\n");
    printf("Stock deducted successfully!\n");
    printf("Sales history updated successfully!\n");
}

/* ================= SALES HISTORY ================= */

void showSalesHistory()
{
    FILE *fp = fopen(SALES_FILE, "rb");

    printf("\n========== SALES HISTORY ==========\n");

    if (fp == NULL) {
        printf("No sales history available!\n");
        return;
    }

    Sale s;
    int found = 0;
    double grandTotal = 0;

    printf("%-20s %-18s %-6s %-10s %-10s\n",
           "Medicine", "Customer", "Qty", "Price", "Total");

    printf("---------------------------------------------------------------------\n");

    while (fread(&s, sizeof(Sale), 1, fp) == 1) {

        printf("%-20.20s %-18.18s %-6d %-10.2f %-10.2f\n",
               s.medicineName,
               s.customer,
               s.quantity,
               s.price,
               s.total);

        grandTotal += s.total;
        found++;
    }

    fclose(fp);

    if (found == 0) {
        printf("No sales records found!\n");
        return;
    }

    printf("---------------------------------------------------------------------\n");
    printf("Total sales records: %d\n", found);
    printf("Total sales amount: Rs. %.2f\n", grandTotal);
}

/* ================= TOP SELLING MEDICINES ================= */

void topSellingMedicines()
{
    FILE *fp = fopen(SALES_FILE, "rb");

    printf("\n========== TOP SELLING MEDICINES ==========\n");

    if (fp == NULL) {
        printf("No sales history available!\n");
        return;
    }

    int ids[MAX];
    int quantities[MAX];
    char names[MAX][60];
    int used = 0;

    Sale s;

    while (fread(&s, sizeof(Sale), 1, fp) == 1) {

        int found = 0;

        for (int i = 0; i < used; i++) {

            if (ids[i] == s.medicineID) {
                quantities[i] += s.quantity;
                found = 1;
                break;
            }
        }

        if (!found && used < MAX) {
            ids[used] = s.medicineID;
            quantities[used] = s.quantity;
            strcpy(names[used], s.medicineName);
            used++;
        }
    }

    fclose(fp);

    if (used == 0) {
        printf("No sales records found!\n");
        return;
    }

    /* Sort by quantity sold in descending order */

    for (int i = 0; i < used - 1; i++) {
        for (int j = i + 1; j < used; j++) {

            if (quantities[j] > quantities[i]) {

                int temp = quantities[i];
                quantities[i] = quantities[j];
                quantities[j] = temp;

                temp = ids[i];
                ids[i] = ids[j];
                ids[j] = temp;

                char tempName[60];
                strcpy(tempName, names[i]);
                strcpy(names[i], names[j]);
                strcpy(names[j], tempName);
            }
        }
    }

    printf("%-8s %-25s %-15s\n",
           "Rank", "Medicine", "Quantity Sold");

    printf("-----------------------------------------------\n");

    int limit = used < 10 ? used : 10;

    for (int i = 0; i < limit; i++) {
        printf("%-8d %-25s %-15d\n",
               i + 1, names[i], quantities[i]);
    }
}

/* ================= MAIN MENU ================= */

int main()
{
    loadData();

    int choice;

    printf("\n================================================\n");
    printf("       ADVANCED PHARMACY MANAGEMENT SYSTEM\n");
    printf("================================================\n");

    while (1) {

        printf("\n=============== MAIN MENU ===============\n");

        printf("1.  Add Medicine\n");
        printf("2.  Search Medicine (Auto Suggestions)\n");
        printf("3.  Display All Medicines\n");
        printf("4.  Update Medicine\n");
        printf("5.  Delete Medicine\n");
        printf("6.  Check Expiry Dates\n");
        printf("7.  Generate Bill (Search Medicines and Add)\n");
        printf("8.  Display Sales History\n");
        printf("9.  Top Selling Medicines\n");
        printf("10. Total Inventory Value\n");
        printf("11. Exit\n");

        printf("=========================================\n");

        choice = readInt("Enter your choice: ");

        switch (choice) {

            case 1:
                addMedicine();
                break;

            case 2:
                searchMedicine();
                break;

            case 3:
                displayAll();
                break;

            case 4:
                updateMedicine();
                break;

            case 5:
                deleteMedicine();
                break;

            case 6:
                checkExpiry();
                break;

            case 7:
                generateBill();
                break;

            case 8:
                showSalesHistory();
                break;

            case 9:
                topSellingMedicines();
                break;

            case 10:
                inventoryValue();
                break;

            case 11:
                saveData();

                printf("\nThank you for using Pharmacy Management System!\n");
                return 0;

            default:
                printf("\nInvalid choice! Please try again.\n");
        }
    }

    return 0;
}
