
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define DIRECTIONS 4
#define MAX_GREEN 30
#define MIN_GREEN 10

enum { NORTH, SOUTH, EAST, WEST };

const char *direction[DIRECTIONS] = {
    "NORTH", "SOUTH", "EAST", "WEST"
};

int vehicles[DIRECTIONS] = {0, 0, 0, 0};
int totalServed = 0;
int totalArrived = 0;
int totalEmergency = 0;
int totalCycles = 0;

/* Read an integer safely */
int getNumber(const char *message, int min, int max)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        printf("%s", message);

        if (fgets(line, sizeof(line), stdin) == NULL)
            continue;

        if (sscanf(line, "%d %c", &value, &extra) == 1 &&
            value >= min && value <= max) {
            return value;
        }

        printf("Invalid input! Enter a number from %d to %d.\n",
               min, max);
    }
}

/* Display the traffic signals */
void displaySignals(int greenDirection1, int greenDirection2)
{
    int i;

    printf("\n----------------------------------\n");
    printf("       TRAFFIC SIGNAL STATUS\n");
    printf("----------------------------------\n");

    for (i = 0; i < DIRECTIONS; i++) {
        if (i == greenDirection1 || i == greenDirection2)
            printf("%-8s : GREEN\n", direction[i]);
        else
            printf("%-8s : RED\n", direction[i]);
    }
}

/* Display vehicle counts */
void displayVehicles(void)
{
    int i;

    printf("\n--------- VEHICLE COUNTS ---------\n");

    for (i = 0; i < DIRECTIONS; i++) {
        printf("%-8s : %d vehicles\n",
               direction[i], vehicles[i]);
    }
}

/* Determine traffic density */
const char *getDensity(int count)
{
    if (count <= 5)
        return "LOW";
    else if (count <= 15)
        return "MEDIUM";
    else
        return "HIGH";
}

/* Display traffic density */
void displayDensity(void)
{
    int i;

    printf("\n--------- TRAFFIC DENSITY ---------\n");

    for (i = 0; i < DIRECTIONS; i++) {
        printf("%-8s : %-8s (%d vehicles)\n",
               direction[i],
               getDensity(vehicles[i]),
               vehicles[i]);
    }
}

/* Add vehicles */
void addVehicles(void)
{
    int i, count;

    printf("\n------ ADD NEW VEHICLES ------\n");

    for (i = 0; i < DIRECTIONS; i++) {
        char message[100];

        snprintf(message, sizeof(message),
                 "New vehicles from %s (0-100): ",
                 direction[i]);

        count = getNumber(message, 0, 100);

        vehicles[i] += count;
        totalArrived += count;
    }

    printf("\nVehicles successfully added!\n");
}

/* Calculate adaptive green time */
int calculateGreenTime(int d1, int d2)
{
    int maxVehicles = vehicles[d1];

    if (vehicles[d2] > maxVehicles)
        maxVehicles = vehicles[d2];

    int greenTime = MIN_GREEN + maxVehicles * 2;

    if (greenTime > MAX_GREEN)
        greenTime = MAX_GREEN;

    return greenTime;
}

/* Calculate vehicles passing during green signal */
int processTraffic(int d, int greenTime)
{
    int capacity = greenTime / 3;
    int passed;

    if (vehicles[d] < capacity)
        passed = vehicles[d];
    else
        passed = capacity;

    vehicles[d] -= passed;
    totalServed += passed;

    return passed;
}

/* Save simulation history */
void saveHistory(const char *event, const char *dir,
                 int served, int greenTime)
{
    FILE *fp = fopen("traffic_history.txt", "a");

    if (fp == NULL) {
        printf("Warning: Unable to save history.\n");
        return;
    }

    time_t now = time(NULL);
    char *date = ctime(&now);

    if (date != NULL) {
        date[strcspn(date, "\n")] = '\0';

        fprintf(fp,
                "%s | %s | %s | Served: %d | Green: %d sec\n",
                date, event, dir, served, greenTime);
    }

    fclose(fp);
}

/* Display yellow and clearance signals */
void transitionSignals(void)
{
    printf("\nYELLOW SIGNAL: 3 seconds\n");
    printf("ALL RED CLEARANCE: 2 seconds\n");
    printf("Waiting for intersection to clear...\n");
}

/* Automatic traffic control */
void automaticMode(void)
{
    int greenTime, served1, served2;
    int choice;

    printf("\n===== AUTOMATIC TRAFFIC MODE =====\n");

    printf("1. North-South phase\n");
    printf("2. East-West phase\n");
    printf("3. Complete cycle\n");

    choice = getNumber("Enter choice: ", 1, 3);

    if (choice == 1 || choice == 3) {
        greenTime = calculateGreenTime(NORTH, SOUTH);

        printf("\nNORTH-SOUTH SIGNAL ACTIVE\n");
        displaySignals(NORTH, SOUTH);

        printf("\nGreen duration: %d seconds\n", greenTime);

        served1 = processTraffic(NORTH, greenTime);
        served2 = processTraffic(SOUTH, greenTime);

        printf("North vehicles passed: %d\n", served1);
        printf("South vehicles passed: %d\n", served2);

        printf("Remaining North: %d\n", vehicles[NORTH]);
        printf("Remaining South: %d\n", vehicles[SOUTH]);

        totalCycles++;

        saveHistory("AUTOMATIC", "NORTH-SOUTH",
                    served1 + served2, greenTime);

        transitionSignals();
    }

    if (choice == 2 || choice == 3) {
        greenTime = calculateGreenTime(EAST, WEST);

        printf("\nEAST-WEST SIGNAL ACTIVE\n");
        displaySignals(EAST, WEST);

        printf("\nGreen duration: %d seconds\n", greenTime);

        served1 = processTraffic(EAST, greenTime);
        served2 = processTraffic(WEST, greenTime);

        printf("East vehicles passed: %d\n", served1);
        printf("West vehicles passed: %d\n", served2);

        printf("Remaining East: %d\n", vehicles[EAST]);
        printf("Remaining West: %d\n", vehicles[WEST]);

        totalCycles++;

        saveHistory("AUTOMATIC", "EAST-WEST",
                    served1 + served2, greenTime);

        transitionSignals();
    }
}

/* Manual traffic control */
void manualMode(void)
{
    int d, greenTime, passed;

    printf("\n======= MANUAL CONTROL =======\n");

    printf("1. NORTH\n");
    printf("2. SOUTH\n");
    printf("3. EAST\n");
    printf("4. WEST\n");

    d = getNumber("Select green direction: ", 1, 4) - 1;

    greenTime = getNumber(
        "Enter green time (5-30 seconds): ", 5, 30);

    printf("\nMANUAL SIGNAL ACTIVE\n");
    displaySignals(d, -1);

    passed = processTraffic(d, greenTime);

    printf("\nVehicles passed: %d\n", passed);
    printf("Vehicles remaining: %d\n", vehicles[d]);

    saveHistory("MANUAL", direction[d], passed, greenTime);

    transitionSignals();
}

/* Emergency vehicle priority */
void emergencyMode(void)
{
    int d, greenTime = 15, passed;

    printf("\n===== EMERGENCY VEHICLE MODE =====\n");

    printf("Select emergency vehicle direction:\n");
    printf("1. NORTH\n");
    printf("2. SOUTH\n");
    printf("3. EAST\n");
    printf("4. WEST\n");

    d = getNumber("Enter direction: ", 1, 4) - 1;

    printf("\nWARNING: EMERGENCY VEHICLE DETECTED!\n");
    printf("All normal signals changed to RED.\n");

    printf("ALL RED CLEARANCE: 3 seconds\n");

    printf("\nEmergency direction: %s\n", direction[d]);
    printf("Emergency signal: GREEN\n");

    displaySignals(d, -1);

    passed = processTraffic(d, greenTime);

    totalEmergency++;

    printf("\nEmergency vehicles passed: %d\n", passed);
    printf("Remaining vehicles: %d\n", vehicles[d]);

    saveHistory("EMERGENCY", direction[d], passed, greenTime);

    printf("\nEmergency priority completed.\n");
    printf("All signals returned to RED.\n");
}

/* Congestion monitoring */
void checkCongestion(void)
{
    int i;

    printf("\n======= CONGESTION REPORT =======\n");

    for (i = 0; i < DIRECTIONS; i++) {
        printf("%-8s : ", direction[i]);

        if (vehicles[i] > 20)
            printf("SEVERE CONGESTION!\n");
        else if (vehicles[i] > 10)
            printf("HIGH CONGESTION\n");
        else if (vehicles[i] > 5)
            printf("MODERATE TRAFFIC\n");
        else
            printf("NORMAL TRAFFIC\n");
    }
}

/* Display overall statistics */
void displayStatistics(void)
{
    int totalWaiting = 0;
    int i;

    for (i = 0; i < DIRECTIONS; i++)
        totalWaiting += vehicles[i];

    printf("\n======= TRAFFIC STATISTICS =======\n");

    printf("Total vehicles arrived : %d\n", totalArrived);
    printf("Total vehicles served  : %d\n", totalServed);
    printf("Total vehicles waiting : %d\n", totalWaiting);
    printf("Emergency events       : %d\n", totalEmergency);
    printf("Traffic phases run     : %d\n", totalCycles);

    printf("\nTotal recorded vehicles: %d\n",
           totalServed + totalWaiting);
}

/* Display saved history */
void displayHistory(void)
{
    FILE *fp = fopen("traffic_history.txt", "r");
    char line[300];

    printf("\n======= SIMULATION HISTORY =======\n");

    if (fp == NULL) {
        printf("No history available yet.\n");
        return;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
        printf("%s", line);

    fclose(fp);
}

/* Main program */
int main(void)
{
    int choice;

    printf("\n");
    printf("========================================\n");
    printf("   INTELLIGENT TRAFFIC INTERSECTION\n");
    printf("             SIMULATION\n");
    printf("========================================\n");

    while (1) {
        printf("\n============== MAIN MENU ==============\n");
        printf("1. Add Vehicles\n");
        printf("2. Automatic Traffic Control\n");
        printf("3. Manual Traffic Control\n");
        printf("4. Emergency Vehicle Priority\n");
        printf("5. View Vehicle Counts\n");
        printf("6. Check Traffic Density\n");
        printf("7. Congestion Monitoring\n");
        printf("8. Traffic Statistics\n");
        printf("9. View Simulation History\n");
        printf("10. Exit\n");

        choice = getNumber("\nEnter your choice: ", 1, 10);

        switch (choice) {
            case 1:
                addVehicles();
                break;

            case 2:
                automaticMode();
                break;

            case 3:
                manualMode();
                break;

            case 4:
                emergencyMode();
                break;

            case 5:
                displayVehicles();
                break;

            case 6:
                displayDensity();
                break;

            case 7:
                checkCongestion();
                break;

            case 8:
                displayStatistics();
                break;

            case 9:
                displayHistory();
                break;

            case 10:
                printf("\nThank you for using the system!\n");
                printf("Traffic simulation ended.\n");
                return 0;
        }
    }

    return 0;
}
