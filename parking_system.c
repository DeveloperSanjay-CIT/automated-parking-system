/*
 * ============================================================================
 *  Team 11: Automated Parking Space Detection and Allocation System
 * ============================================================================
 *  Language   : C (Basic Concepts Only)
 *  Concepts   : Structures, Arrays, Functions, Loops, Conditionals,
 *               Strings, Basic File Handling, Standard Time Library
 *
 *  Features:
 *    1. Display total, occupied, and available parking slots (with slot map).
 *    2. Automatically detect & allocate free slots (or manual slot choice).
 *    3. Prevent duplicate slot allocation and duplicate vehicle entry.
 *    4. Record vehicle entry and exit times (System time or Manual HH:MM).
 *    5. Calculate parking charges based on duration and print receipt.
 *    6. Generate and save daily parking utilization reports to a text file.
 *    7. Search currently parked vehicle by registration number.
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

/* ---------------- Configuration Constants ---------------- */
#define TOTAL_TWO_WHEELER_SLOTS   5
#define TOTAL_FOUR_WHEELER_SLOTS  5
#define TOTAL_SLOTS               (TOTAL_TWO_WHEELER_SLOTS + TOTAL_FOUR_WHEELER_SLOTS)

#define RATE_TWO_WHEELER          10.0   /* Rs. per hour */
#define RATE_FOUR_WHEELER         20.0   /* Rs. per hour */

#define MAX_RECORDS               200
#define PLATE_LEN                 20
#define REPORT_FILE               "daily_report.txt"
#define LOG_FILE                  "parking_log.txt"

/* ---------------- Data Structures ---------------- */
struct TimeStamp {
    int hour;
    int minute;
};

struct ParkingSlot {
    int slotId;                  /* 1 to TOTAL_SLOTS */
    int type;                    /* 1 = Two-Wheeler, 2 = Four-Wheeler */
    int isOccupied;              /* 0 = Available, 1 = Occupied */
    char vehicleNumber[PLATE_LEN];
    struct TimeStamp entryTime;
    int recordIndex;             /* Index in records[] array */
};

struct ParkingRecord {
    int recordId;
    int slotId;
    int type;                    /* 1 = Two-Wheeler, 2 = Four-Wheeler */
    char vehicleNumber[PLATE_LEN];
    struct TimeStamp entryTime;
    struct TimeStamp exitTime;
    int durationMinutes;
    int billableHours;
    double charge;
    int isActive;                /* 1 = Currently parked, 0 = Exited */
};

/* ---------------- Global Variables (Simple State) ---------------- */
struct ParkingSlot slots[TOTAL_SLOTS];
struct ParkingRecord records[MAX_RECORDS];
int recordCount = 0;
int peakOccupied = 0;
double totalRevenue = 0.0;
char currentDate[20];

/* ---------------- Function Prototypes ---------------- */
void initializeSystem(void);
void clearInputBuffer(void);
void toUpperCase(char str[]);
void getCurrentDateString(char buffer[], int size);
struct TimeStamp getTimeInput(const char label[]);
int readMenuChoice(int min, int max);
int countOccupiedSlots(int typeFilter);
int findVehicleSlot(const char vehicleNumber[]);
int findFirstAvailableSlot(int type);
const char *getVehicleTypeName(int type);
double getRateByType(int type);
int calculateDurationMinutes(struct TimeStamp entry, struct TimeStamp exitTime);

void readVehicleNumber(char buffer[], int size);
void displayMenu(void);
void displaySlotStatus(void);
void allocateParkingSlot(void);
void releaseParkingSlot(void);
void searchVehicle(void);
void generateDailyReport(void);
void saveRecordToLog(struct ParkingRecord rec);

/* ---------------- Main Function ---------------- */
int main(void) {
    int choice;

    initializeSystem();

    printf("\n============================================================\n");
    printf("   TEAM 11: AUTOMATED PARKING SPACE DETECTION & ALLOCATION  \n");
    printf("============================================================\n");
    printf("  Date              : %s\n", currentDate);
    printf("  Two-Wheeler Slots : %d (Slots 1 - %d) | Rate: Rs. %.2f/hr\n",
           TOTAL_TWO_WHEELER_SLOTS, TOTAL_TWO_WHEELER_SLOTS, RATE_TWO_WHEELER);
    printf("  Four-Wheeler Slots: %d (Slots %d - %d) | Rate: Rs. %.2f/hr\n",
           TOTAL_FOUR_WHEELER_SLOTS, TOTAL_TWO_WHEELER_SLOTS + 1, TOTAL_SLOTS, RATE_FOUR_WHEELER);
    printf("============================================================\n");

    do {
        displayMenu();
        printf("Enter your choice (1-6): ");
        choice = readMenuChoice(1, 6);

        switch (choice) {
            case 1:
                displaySlotStatus();
                break;
            case 2:
                allocateParkingSlot();
                break;
            case 3:
                releaseParkingSlot();
                break;
            case 4:
                searchVehicle();
                break;
            case 5:
                generateDailyReport();
                break;
            case 6:
                printf("\nSaving summary report before exit...\n");
                generateDailyReport();
                printf("\nThank you for using the Automated Parking System. Goodbye!\n");
                break;
        }
    } while (choice != 6);

    return 0;
}

/* ---------------- Initialization & Helpers ---------------- */
void initializeSystem(void) {
    int i;
    getCurrentDateString(currentDate, sizeof(currentDate));

    for (i = 0; i < TOTAL_SLOTS; i++) {
        slots[i].slotId = i + 1;
        if (i < TOTAL_TWO_WHEELER_SLOTS) {
            slots[i].type = 1;   /* Two-Wheeler */
        } else {
            slots[i].type = 2;   /* Four-Wheeler */
        }
        slots[i].isOccupied = 0;
        strcpy(slots[i].vehicleNumber, "");
        slots[i].entryTime.hour = 0;
        slots[i].entryTime.minute = 0;
        slots[i].recordIndex = -1;
    }

    recordCount = 0;
    peakOccupied = 0;
    totalRevenue = 0.0;
}

void clearInputBuffer(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* Discard remaining characters */
    }
}

void toUpperCase(char str[]) {
    int i;
    for (i = 0; str[i] != '\0'; i++) {
        str[i] = (char)toupper((unsigned char)str[i]);
    }
}

void getCurrentDateString(char buffer[], int size) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    snprintf(buffer, size, "%04d-%02d-%02d",
             t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);
}

int readMenuChoice(int min, int max) {
    int value;
    while (1) {
        if (scanf("%d", &value) == 1 && value >= min && value <= max) {
            clearInputBuffer();
            return value;
        }
        clearInputBuffer();
        printf("Invalid input. Please enter a number between %d and %d: ", min, max);
    }
}

struct TimeStamp getTimeInput(const char label[]) {
    struct TimeStamp ts;
    int mode;

    printf("\nSelect %s Time Option:\n", label);
    printf("  1. Use Current System Time\n");
    printf("  2. Enter Time Manually (HH:MM in 24-hour format)\n");
    printf("Choice: ");
    mode = readMenuChoice(1, 2);

    if (mode == 1) {
        time_t now = time(NULL);
        struct tm *t = localtime(&now);
        ts.hour = t->tm_hour;
        ts.minute = t->tm_min;
        printf("Recorded %s Time: %02d:%02d\n", label, ts.hour, ts.minute);
    } else {
        while (1) {
            printf("Enter %s Time (HH MM, e.g., 09 30 or 14 45): ", label);
            if (scanf("%d %d", &ts.hour, &ts.minute) == 2 &&
                ts.hour >= 0 && ts.hour <= 23 &&
                ts.minute >= 0 && ts.minute <= 59) {
                clearInputBuffer();
                printf("Recorded %s Time: %02d:%02d\n", label, ts.hour, ts.minute);
                break;
            }
            clearInputBuffer();
            printf("Invalid time! Hour must be 0-23 and Minute must be 0-59.\n");
        }
    }

    return ts;
}

int countOccupiedSlots(int typeFilter) {
    int i, count = 0;
    for (i = 0; i < TOTAL_SLOTS; i++) {
        if (slots[i].isOccupied && (typeFilter == 0 || slots[i].type == typeFilter)) {
            count++;
        }
    }
    return count;
}

int findVehicleSlot(const char vehicleNumber[]) {
    int i;
    for (i = 0; i < TOTAL_SLOTS; i++) {
        if (slots[i].isOccupied && strcmp(slots[i].vehicleNumber, vehicleNumber) == 0) {
            return i; /* Return array index */
        }
    }
    return -1;
}

int findFirstAvailableSlot(int type) {
    int i;
    for (i = 0; i < TOTAL_SLOTS; i++) {
        if (slots[i].type == type && slots[i].isOccupied == 0) {
            return i; /* Return array index */
        }
    }
    return -1;
}

const char *getVehicleTypeName(int type) {
    if (type == 1) {
        return "Two-Wheeler";
    }
    return "Four-Wheeler";
}

double getRateByType(int type) {
    if (type == 1) {
        return RATE_TWO_WHEELER;
    }
    return RATE_FOUR_WHEELER;
}

int calculateDurationMinutes(struct TimeStamp entry, struct TimeStamp exitTime) {
    int entryTotal = entry.hour * 60 + entry.minute;
    int exitTotal = exitTime.hour * 60 + exitTime.minute;

    /* Reject exit time earlier than entry time */
    if (exitTotal < entryTotal) {
        return -1;
    }
    return exitTotal - entryTotal;
}

void readVehicleNumber(char buffer[], int size) {
    if (fgets(buffer, size, stdin) == NULL) {
        buffer[0] = '\0';
        return;
    }
    if (strchr(buffer, '\n') == NULL) {
        clearInputBuffer();
    } else {
        buffer[strcspn(buffer, "\n")] = '\0';
    }
    toUpperCase(buffer);
}

/* ---------------- Core Application Functions ---------------- */
void displayMenu(void) {
    printf("\n------------------------- MAIN MENU ------------------------\n");
    printf("  1. Display Parking Slot Status (Total / Occupied / Free)\n");
    printf("  2. Vehicle Entry (Detect & Allocate Parking Slot)\n");
    printf("  3. Vehicle Exit (Release Slot & Calculate Charges)\n");
    printf("  4. Search Parked Vehicle\n");
    printf("  5. Generate Daily Parking Utilization Report\n");
    printf("  6. Exit\n");
    printf("------------------------------------------------------------\n");
}

void displaySlotStatus(void) {
    int i;
    int totalOccupied = countOccupiedSlots(0);
    int totalAvailable = TOTAL_SLOTS - totalOccupied;
    int twoOcc = countOccupiedSlots(1);
    int fourOcc = countOccupiedSlots(2);
    double occupancyPercent = ((double)totalOccupied / TOTAL_SLOTS) * 100.0;

    printf("\n==================== PARKING SLOT STATUS ===================\n");
    printf("  Total Slots     : %d\n", TOTAL_SLOTS);
    printf("  Occupied Slots  : %d (Two-Wheeler: %d, Four-Wheeler: %d)\n",
           totalOccupied, twoOcc, fourOcc);
    printf("  Available Slots : %d (Two-Wheeler: %d, Four-Wheeler: %d)\n",
           totalAvailable,
           TOTAL_TWO_WHEELER_SLOTS - twoOcc,
           TOTAL_FOUR_WHEELER_SLOTS - fourOcc);
    printf("  Occupancy Rate  : %.1f%%\n", occupancyPercent);
    printf("------------------------------------------------------------\n");

    printf("Visual Slot Map ([FREE] = Available, [OCC ] = Occupied):\n  2W: ");
    for (i = 0; i < TOTAL_TWO_WHEELER_SLOTS; i++) {
        printf("[S%02d:%s] ", slots[i].slotId, slots[i].isOccupied ? "OCC " : "FREE");
    }
    printf("\n  4W: ");
    for (i = TOTAL_TWO_WHEELER_SLOTS; i < TOTAL_SLOTS; i++) {
        printf("[S%02d:%s] ", slots[i].slotId, slots[i].isOccupied ? "OCC " : "FREE");
    }
    printf("\n------------------------------------------------------------\n");

    printf("%-6s %-14s %-10s %-16s %-8s\n",
           "Slot", "Vehicle Type", "Status", "Vehicle No.", "Entry");
    printf("------------------------------------------------------------\n");
    for (i = 0; i < TOTAL_SLOTS; i++) {
        if (slots[i].isOccupied) {
            printf("S%02d    %-14s %-10s %-16s %02d:%02d\n",
                   slots[i].slotId,
                   getVehicleTypeName(slots[i].type),
                   "OCCUPIED",
                   slots[i].vehicleNumber,
                   slots[i].entryTime.hour,
                   slots[i].entryTime.minute);
        } else {
            printf("S%02d    %-14s %-10s %-16s %-8s\n",
                   slots[i].slotId,
                   getVehicleTypeName(slots[i].type),
                   "AVAILABLE",
                   "-",
                   "-");
        }
    }
    printf("============================================================\n");
}

void allocateParkingSlot(void) {
    char vehicleNumber[PLATE_LEN];
    int type, allocMode, slotIndex = -1, chosenSlotId;
    struct TimeStamp entryTime;
    int currentOccupied;

    if (recordCount >= MAX_RECORDS) {
        printf("\n[ERROR] Daily record limit (%d) reached. Cannot log more entries.\n", MAX_RECORDS);
        return;
    }

    printf("\n------------------ VEHICLE ENTRY & ALLOCATION --------------\n");
    printf("Select Vehicle Type:\n");
    printf("  1. Two-Wheeler  (Rs. %.2f/hr)\n", RATE_TWO_WHEELER);
    printf("  2. Four-Wheeler (Rs. %.2f/hr)\n", RATE_FOUR_WHEELER);
    printf("Choice: ");
    type = readMenuChoice(1, 2);

    /* Quick detection check before asking for details */
    if (findFirstAvailableSlot(type) == -1) {
        printf("\n[FULL] Sorry! No %s parking slots are currently available.\n",
               getVehicleTypeName(type));
        return;
    }

    printf("Enter Vehicle Registration Number (e.g., TN09AB1234): ");
    readVehicleNumber(vehicleNumber, sizeof(vehicleNumber));

    if (strlen(vehicleNumber) == 0) {
        printf("\n[ERROR] Vehicle number cannot be empty.\n");
        return;
    }

    /* Prevent duplicate entry of the same vehicle */
    slotIndex = findVehicleSlot(vehicleNumber);
    if (slotIndex != -1) {
        printf("\n[DUPLICATE PREVENTED] Vehicle %s is already parked in Slot S%02d!\n",
               vehicleNumber, slots[slotIndex].slotId);
        return;
    }

    printf("\nAllocation Mode:\n");
    printf("  1. Automatic Allocation (Detect Nearest Available Slot)\n");
    printf("  2. Manual Slot Selection\n");
    printf("Choice: ");
    allocMode = readMenuChoice(1, 2);

    if (allocMode == 1) {
        slotIndex = findFirstAvailableSlot(type);
        printf("System detected nearest available %s slot: S%02d\n",
               getVehicleTypeName(type), slots[slotIndex].slotId);
    } else {
        int startId = (type == 1) ? 1 : TOTAL_TWO_WHEELER_SLOTS + 1;
        int endId   = (type == 1) ? TOTAL_TWO_WHEELER_SLOTS : TOTAL_SLOTS;

        printf("Enter desired %s Slot Number (%d - %d): ",
               getVehicleTypeName(type), startId, endId);
        chosenSlotId = readMenuChoice(startId, endId);
        slotIndex = chosenSlotId - 1;

        /* Prevent duplicate slot allocation */
        if (slots[slotIndex].isOccupied) {
            printf("\n[DUPLICATE PREVENTED] Slot S%02d is already occupied by %s!\n",
                   slots[slotIndex].slotId, slots[slotIndex].vehicleNumber);
            printf("Please choose another slot or use Automatic Allocation.\n");
            return;
        }
    }

    entryTime = getTimeInput("Entry");

    /* Update slot details */
    slots[slotIndex].isOccupied = 1;
    strcpy(slots[slotIndex].vehicleNumber, vehicleNumber);
    slots[slotIndex].entryTime = entryTime;
    slots[slotIndex].recordIndex = recordCount;

    /* Create parking log record */
    records[recordCount].recordId = recordCount + 1;
    records[recordCount].slotId = slots[slotIndex].slotId;
    records[recordCount].type = type;
    strcpy(records[recordCount].vehicleNumber, vehicleNumber);
    records[recordCount].entryTime = entryTime;
    records[recordCount].exitTime.hour = 0;
    records[recordCount].exitTime.minute = 0;
    records[recordCount].durationMinutes = 0;
    records[recordCount].billableHours = 0;
    records[recordCount].charge = 0.0;
    records[recordCount].isActive = 1;
    recordCount++;

    /* Track peak occupancy for daily report */
    currentOccupied = countOccupiedSlots(0);
    if (currentOccupied > peakOccupied) {
        peakOccupied = currentOccupied;
    }

    printf("\n==================== ALLOCATION SUCCESS ====================\n");
    printf("  Ticket ID    : T-%03d\n", records[recordCount - 1].recordId);
    printf("  Vehicle No.  : %s\n", vehicleNumber);
    printf("  Vehicle Type : %s\n", getVehicleTypeName(type));
    printf("  Allocated To : Slot S%02d\n", slots[slotIndex].slotId);
    printf("  Entry Time   : %02d:%02d\n", entryTime.hour, entryTime.minute);
    printf("  Status       : PARKED\n");
    printf("============================================================\n");
}

void releaseParkingSlot(void) {
    char vehicleNumber[PLATE_LEN];
    int slotIndex, recIdx, durationMins, billableHours;
    double rate, amount;
    struct TimeStamp exitTime;

    if (countOccupiedSlots(0) == 0) {
        printf("\n[INFO] Parking lot is currently empty. No vehicles to exit.\n");
        return;
    }

    printf("\n----------------- VEHICLE EXIT & BILLING -------------------\n");
    printf("Enter Vehicle Registration Number to Exit: ");
    readVehicleNumber(vehicleNumber, sizeof(vehicleNumber));

    slotIndex = findVehicleSlot(vehicleNumber);
    if (slotIndex == -1) {
        printf("\n[NOT FOUND] Vehicle %s is not currently parked in the lot.\n", vehicleNumber);
        return;
    }

    printf("Vehicle found in Slot S%02d (Entry Time: %02d:%02d).\n",
           slots[slotIndex].slotId,
           slots[slotIndex].entryTime.hour,
           slots[slotIndex].entryTime.minute);

    exitTime = getTimeInput("Exit");
    durationMins = calculateDurationMinutes(slots[slotIndex].entryTime, exitTime);

    while (durationMins < 0) {
        printf("\n[ERROR] Exit time (%02d:%02d) cannot be earlier than entry time (%02d:%02d)!\n",
               exitTime.hour, exitTime.minute,
               slots[slotIndex].entryTime.hour, slots[slotIndex].entryTime.minute);
        exitTime = getTimeInput("Exit");
        durationMins = calculateDurationMinutes(slots[slotIndex].entryTime, exitTime);
    }

    /* Minimum 1 hour billing; round up any partial hour */
    if (durationMins == 0) {
        billableHours = 1;
    } else {
        billableHours = (durationMins + 59) / 60;
    }

    rate = getRateByType(slots[slotIndex].type);
    amount = billableHours * rate;

    /* Update record */
    recIdx = slots[slotIndex].recordIndex;
    records[recIdx].exitTime = exitTime;
    records[recIdx].durationMinutes = durationMins;
    records[recIdx].billableHours = billableHours;
    records[recIdx].charge = amount;
    records[recIdx].isActive = 0;

    totalRevenue += amount;
    saveRecordToLog(records[recIdx]);

    /* Free the parking slot */
    slots[slotIndex].isOccupied = 0;
    strcpy(slots[slotIndex].vehicleNumber, "");
    slots[slotIndex].entryTime.hour = 0;
    slots[slotIndex].entryTime.minute = 0;
    slots[slotIndex].recordIndex = -1;

    /* Print parking receipt */
    printf("\n====================== PARKING RECEIPT =====================\n");
    printf("  Date            : %s\n", currentDate);
    printf("  Receipt ID      : R-%03d\n", records[recIdx].recordId);
    printf("  Vehicle No.     : %s\n", records[recIdx].vehicleNumber);
    printf("  Vehicle Type    : %s\n", getVehicleTypeName(records[recIdx].type));
    printf("  Slot Released   : S%02d\n", records[recIdx].slotId);
    printf("  Entry Time      : %02d:%02d\n",
           records[recIdx].entryTime.hour, records[recIdx].entryTime.minute);
    printf("  Exit Time       : %02d:%02d\n", exitTime.hour, exitTime.minute);
    printf("  Total Duration  : %d hr(s) %d min(s)\n", durationMins / 60, durationMins % 60);
    printf("  Billable Hours  : %d hr(s) (Min. 1 hr, rounded up)\n", billableHours);
    printf("  Hourly Rate     : Rs. %.2f\n", rate);
    printf("------------------------------------------------------------\n");
    printf("  TOTAL CHARGE    : Rs. %.2f\n", amount);
    printf("============================================================\n");
    printf("Slot S%02d is now AVAILABLE for incoming vehicles.\n", records[recIdx].slotId);
}

void searchVehicle(void) {
    char vehicleNumber[PLATE_LEN];
    int slotIndex;

    printf("\n------------------- SEARCH PARKED VEHICLE ------------------\n");
    printf("Enter Vehicle Registration Number: ");
    readVehicleNumber(vehicleNumber, sizeof(vehicleNumber));

    slotIndex = findVehicleSlot(vehicleNumber);
    if (slotIndex == -1) {
        printf("\nVehicle %s is NOT currently parked.\n", vehicleNumber);
    } else {
        printf("\n[FOUND]\n");
        printf("  Vehicle No.  : %s\n", slots[slotIndex].vehicleNumber);
        printf("  Vehicle Type : %s\n", getVehicleTypeName(slots[slotIndex].type));
        printf("  Parked Slot  : S%02d\n", slots[slotIndex].slotId);
        printf("  Entry Time   : %02d:%02d\n",
               slots[slotIndex].entryTime.hour, slots[slotIndex].entryTime.minute);
    }
}

void saveRecordToLog(struct ParkingRecord rec) {
    FILE *fp = fopen(LOG_FILE, "a");
    if (fp == NULL) {
        printf("[WARNING] Could not append to log file '%s'.\n", LOG_FILE);
        return;
    }

    fprintf(fp, "%s | R-%03d | S%02d | %-12s | %-12s | %02d:%02d | %02d:%02d | %3d mins | Rs. %.2f\n",
            currentDate,
            rec.recordId,
            rec.slotId,
            getVehicleTypeName(rec.type),
            rec.vehicleNumber,
            rec.entryTime.hour, rec.entryTime.minute,
            rec.exitTime.hour, rec.exitTime.minute,
            rec.durationMinutes,
            rec.charge);
    fclose(fp);
}

void generateDailyReport(void) {
    FILE *fp;
    int i;
    int currentlyOccupied = countOccupiedSlots(0);
    int available = TOTAL_SLOTS - currentlyOccupied;
    int twoCount = 0, fourCount = 0, exitedCount = 0;
    double utilization = ((double)currentlyOccupied / TOTAL_SLOTS) * 100.0;
    double peakUtilization = ((double)peakOccupied / TOTAL_SLOTS) * 100.0;

    for (i = 0; i < recordCount; i++) {
        if (records[i].type == 1) {
            twoCount++;
        } else {
            fourCount++;
        }
        if (!records[i].isActive) {
            exitedCount++;
        }
    }

    /* Display report on console */
    printf("\n============== DAILY PARKING UTILIZATION REPORT ============\n");
    printf("  Date                     : %s\n", currentDate);
    printf("  Total Parking Slots      : %d\n", TOTAL_SLOTS);
    printf("  Currently Occupied       : %d (%.1f%%)\n", currentlyOccupied, utilization);
    printf("  Currently Available      : %d\n", available);
    printf("  Peak Occupied Today      : %d / %d (%.1f%%)\n",
           peakOccupied, TOTAL_SLOTS, peakUtilization);
    printf("  Total Vehicles Entered   : %d\n", recordCount);
    printf("    - Two-Wheelers         : %d\n", twoCount);
    printf("    - Four-Wheelers        : %d\n", fourCount);
    printf("  Vehicles Exited Today    : %d\n", exitedCount);
    printf("  Vehicles Still Parked    : %d\n", currentlyOccupied);
    printf("  Total Revenue Collected  : Rs. %.2f\n", totalRevenue);
    printf("------------------------------------------------------------\n");
    printf("%-5s %-5s %-12s %-12s %-7s %-7s %-8s %-10s\n",
           "ID", "Slot", "Type", "Vehicle No", "Entry", "Exit", "Mins", "Fee(Rs)");
    printf("------------------------------------------------------------\n");

    if (recordCount == 0) {
        printf("  No parking transactions recorded yet today.\n");
    } else {
        for (i = 0; i < recordCount; i++) {
            if (records[i].isActive) {
                printf("T%03d  S%02d   %-12s %-12s %02d:%02d   %-7s %-8s %-10s\n",
                       records[i].recordId,
                       records[i].slotId,
                       getVehicleTypeName(records[i].type),
                       records[i].vehicleNumber,
                       records[i].entryTime.hour, records[i].entryTime.minute,
                       "PARKED",
                       "-",
                       "-");
            } else {
                printf("T%03d  S%02d   %-12s %-12s %02d:%02d   %02d:%02d   %-8d %.2f\n",
                       records[i].recordId,
                       records[i].slotId,
                       getVehicleTypeName(records[i].type),
                       records[i].vehicleNumber,
                       records[i].entryTime.hour, records[i].entryTime.minute,
                       records[i].exitTime.hour, records[i].exitTime.minute,
                       records[i].durationMinutes,
                       records[i].charge);
            }
        }
    }
    printf("============================================================\n");

    /* Save report to file */
    fp = fopen(REPORT_FILE, "w");
    if (fp == NULL) {
        printf("[WARNING] Could not write daily report to '%s'.\n", REPORT_FILE);
        return;
    }

    fprintf(fp, "============== DAILY PARKING UTILIZATION REPORT ============\n");
    fprintf(fp, "  Date                     : %s\n", currentDate);
    fprintf(fp, "  Total Parking Slots      : %d\n", TOTAL_SLOTS);
    fprintf(fp, "  Currently Occupied       : %d (%.1f%%)\n", currentlyOccupied, utilization);
    fprintf(fp, "  Currently Available      : %d\n", available);
    fprintf(fp, "  Peak Occupied Today      : %d / %d (%.1f%%)\n",
            peakOccupied, TOTAL_SLOTS, peakUtilization);
    fprintf(fp, "  Total Vehicles Entered   : %d\n", recordCount);
    fprintf(fp, "    - Two-Wheelers         : %d\n", twoCount);
    fprintf(fp, "    - Four-Wheelers        : %d\n", fourCount);
    fprintf(fp, "  Vehicles Exited Today    : %d\n", exitedCount);
    fprintf(fp, "  Vehicles Still Parked    : %d\n", currentlyOccupied);
    fprintf(fp, "  Total Revenue Collected  : Rs. %.2f\n", totalRevenue);
    fprintf(fp, "------------------------------------------------------------\n");
    fprintf(fp, "%-5s %-5s %-12s %-12s %-7s %-7s %-8s %-10s\n",
            "ID", "Slot", "Type", "Vehicle No", "Entry", "Exit", "Mins", "Fee(Rs)");
    fprintf(fp, "------------------------------------------------------------\n");

    if (recordCount == 0) {
        fprintf(fp, "  No parking transactions recorded yet today.\n");
    } else {
        for (i = 0; i < recordCount; i++) {
            if (records[i].isActive) {
                fprintf(fp, "T%03d  S%02d   %-12s %-12s %02d:%02d   %-7s %-8s %-10s\n",
                        records[i].recordId,
                        records[i].slotId,
                        getVehicleTypeName(records[i].type),
                        records[i].vehicleNumber,
                        records[i].entryTime.hour, records[i].entryTime.minute,
                        "PARKED",
                        "-",
                        "-");
            } else {
                fprintf(fp, "T%03d  S%02d   %-12s %-12s %02d:%02d   %02d:%02d   %-8d %.2f\n",
                        records[i].recordId,
                        records[i].slotId,
                        getVehicleTypeName(records[i].type),
                        records[i].vehicleNumber,
                        records[i].entryTime.hour, records[i].entryTime.minute,
                        records[i].exitTime.hour, records[i].exitTime.minute,
                        records[i].durationMinutes,
                        records[i].charge);
            }
        }
    }
    fprintf(fp, "============================================================\n");
    fclose(fp);

    printf("Report saved successfully to '%s'.\n", REPORT_FILE);
}
