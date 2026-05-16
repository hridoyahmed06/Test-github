#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

// Color Codes for UI
#define RED     "\033[0;31m"
#define GREEN   "\033[0;32m"
#define YELLOW  "\033[0;33m"
#define BLUE    "\033[0;34m"
#define MAGENTA "\033[0;35m"
#define CYAN    "\033[0;36m"
#define WHITE   "\033[0;37m"
#define RESET   "\033[0m"

#define COL 4
#define MAX_TICKETS_PER_USER 10

// ----------------- STRUCTURES -----------------
struct User {
    char username[50];
    char password[50];
    char phone[20];
    struct User *next;
};
struct User *userHead = NULL;

struct Bus {
    char route[50];
    int seat[12][COL];
    struct Bus *next;
};
struct Bus *busHead = NULL;

struct Ticket {
    char username[50];
    char passengerName[50];
    char phone[20];
    char route[50];
    char datetime[50];
    char seatLabel[5];
    int r, c;
    int busType;
    int price;
    struct Ticket *next;
};
struct Ticket *ticketHead = NULL;

// ----------------- UTILITIES -----------------
int isValidPhone(const char *p) {
    if (strlen(p) != 11) return 0;
    if (p[0] != '0' || p[1] != '1') return 0;
    for (int i = 0; i < 11; i++) {
        if (!isdigit(p[i])) return 0;
    }
    return 1;
}

int countUserTickets(char *username) {
    int count = 0;
    struct Ticket *t = ticketHead;
    while (t) {
        if (strcmp(t->username, username) == 0) {
            count++;
        }
        t = t->next;
    }
    return count;
}

void showRoutes() {
    struct Bus *b = busHead;
    int idx = 1;
    printf(CYAN "Available Routes:\n" RESET);
    while (b) {
        printf(YELLOW " %d. " WHITE "%s\n", idx, b->route);
        b = b->next;
        idx++;
    }
}

struct Bus* getBusByNumber(int num) {
    struct Bus *b = busHead;
    int idx = 1;
    while (b && idx < num) {
        b = b->next;
        idx++;
    }
    return b;
}

void showSeats(struct Bus *b, int busType) {
    int maxRows = (busType == 1) ? 9 : 12;
    printf(CYAN "\nSeat Map " GREEN "[O=Free]" RED " [X=Booked]" RESET "\n");
    for (int i = 0; i < maxRows; i++) {
        for (int j = 0; j < COL; j++) {
            if (b->seat[i][j] == 0)
                printf(GREEN " %c%d:O " RESET, 'A' + i, j + 1);
            else
                printf(RED " %c%d:X " RESET, 'A' + i, j + 1);
        }
        printf("\n");
    }
}

// FIXED: Live Date Logic - No "Invalid Month" error possible now
void getValidDate(char *dateStr) {
    int dayInput;

    // 1. Get Current System Time
    time_t t = time(NULL);
    struct tm now = *localtime(&t);

    // Create a reference for "Today at 00:00:00"
    struct tm todayStart = now;
    todayStart.tm_hour = 0; todayStart.tm_min = 0; todayStart.tm_sec = 0;
    time_t todayTime = mktime(&todayStart);

    // Create a reference for "Max Date (Today + 10 days)"
    struct tm maxDateTm = todayStart;
    maxDateTm.tm_mday += 10;
    mktime(&maxDateTm); // Normalizes date (handles month overflow automatically)
    time_t maxTime = mktime(&maxDateTm);

    printf(YELLOW "Current System Date: %02d-%02d-%04d\n", now.tm_mday, now.tm_mon + 1, now.tm_year + 1900);
    printf("You can book from today up to 10 days in advance.\n" RESET);

    while (1) {
        printf(CYAN "Enter Travel Day (Date only, e.g., 20): " RESET);
        if (scanf("%d", &dayInput) != 1) {
            while (getchar() != '\n'); // Clear invalid input
            printf(RED "Invalid input. Please enter a number.\n" RESET);
            continue;
        }

        // Construct date based on Current Month/Year first
        struct tm candidate = todayStart;
        candidate.tm_mday = dayInput;

        // Normalize to check if day is valid in current month (e.g., 31st Feb)
        time_t candTime = mktime(&candidate);

        // If mktime returns -1, or day changed (e.g., 32 becomes 1st next month), it's an invalid date logic
        // We strictly check if the user input matches the resulting day
        if (candidate.tm_mday != dayInput) {
            // This means the day entered doesn't exist in the current month (e.g., entered 31 for April)
            // It might be valid in NEXT month. Let's try next month.

            struct tm candidateNext = todayStart;
            candidateNext.tm_mon++; // Try next month
            candidateNext.tm_mday = dayInput;
            candTime = mktime(&candidateNext);

            if (candidateNext.tm_mday != dayInput) {
                printf(RED "Invalid Day: %d does not exist in current or next month.\n" RESET, dayInput);
                continue;
            }
            candidate = candidateNext; // Use next month's valid date
        }

        // Now we have a valid calendar date in 'candidate'. Check Range.

        // Check 1: Past Date?
        if (candTime < todayTime) {
            printf(RED "Error: That date has already passed. You cannot book for previous dates.\n" RESET);
            continue;
        }

        // Check 2: Beyond 10 days?
        if (candTime > maxTime) {
            char buf[50];
            strftime(buf, sizeof(buf), "%d-%m-%Y", &maxDateTm);
            printf(RED "Error: Booking is only allowed up to %s (10 days limit).\n" RESET, buf);
            continue;
        }

        // Success
        sprintf(dateStr, "%02d-%02d-%04d", candidate.tm_mday, candidate.tm_mon + 1, candidate.tm_year + 1900);
        break;
    }
}

void downloadTicket(struct Ticket *t) {
    char filename[50];
    sprintf(filename, "Ticket_%s_%s.txt", t->seatLabel, t->passengerName);
    FILE *f = fopen(filename, "w");
    if (f == NULL) {
        printf(RED "Error creating file.\n" RESET);
        return;
    }
    fprintf(f, "========================================\n");
    fprintf(f, "           ONLINE BUS TICKET            \n");
    fprintf(f, "========================================\n");
    fprintf(f, "Passenger : %s\n", t->passengerName);
    fprintf(f, "Phone     : %s\n", t->phone);
    fprintf(f, "Route     : %s\n", t->route);
    fprintf(f, "Bus Type  : %s\n", (t->busType == 1) ? "AC" : "Non-AC");
    fprintf(f, "Date      : %s\n", t->datetime);
    fprintf(f, "Seat      : %s\n", t->seatLabel);
    fprintf(f, "Price     : %d TK\n", t->price);
    fprintf(f, "========================================\n");
    fclose(f);
    printf(GREEN "Ticket downloaded successfully! Filename: %s\n" RESET, filename);
}

// ----------------- USER -----------------
void registerUser() {
    struct User *u = malloc(sizeof(struct User));
    memset(u, 0, sizeof(struct User));

    printf(CYAN "Username: " RESET); scanf("%s", u->username);

    struct User *temp = userHead;
    while (temp) {
        if (strcmp(temp->username, u->username) == 0) {
            printf(RED "Username already exists! Please choose a different one.\n" RESET);
            free(u);
            return;
        }
        temp = temp->next;
    }

    printf(CYAN "Password: " RESET); scanf("%s", u->password);
    if (strlen(u->password) < 4) {
        printf(RED "Password must be at least 4 characters!\n" RESET);
        free(u);
        return;
    }

    printf(CYAN "Phone: " RESET); scanf("%s", u->phone);
    if (!isValidPhone(u->phone)) {
        printf(RED "Invalid phone! Must be 11 digits starting with 01.\n" RESET);
        free(u);
        return;
    }

    u->next = userHead; userHead = u;
    printf(GREEN "Registration Successful! Please login to continue.\n" RESET);
}

int loginUser(char *username) {
    char u[50], p[50];
    printf(CYAN "Username: " RESET); scanf("%s", u);
    printf(CYAN "Password: " RESET); scanf("%s", p);
    struct User *t = userHead;
    while (t) {
        if (strcmp(t->username, u) == 0 && strcmp(t->password, p) == 0) {
            strcpy(username, u);
            return 1;
        }
        t = t->next;
    }
    return 0;
}

void bookTicket(char *username) {
    int currentTicketCount = countUserTickets(username);

    printf(YELLOW "You currently have %d active ticket(s).\n" RESET, currentTicketCount);

    if (currentTicketCount >= MAX_TICKETS_PER_USER) {
        printf(RED "Error: You have reached the maximum limit of %d tickets.\n" RESET, MAX_TICKETS_PER_USER);
        return;
    }

    char continueBooking = 'y';

    while (continueBooking == 'y' || continueBooking == 'Y') {

        int remainingSlots = MAX_TICKETS_PER_USER - countUserTickets(username);
        if (remainingSlots <= 0) {
            printf(RED "\nYou have reached the maximum limit of %d tickets.\n" RESET, MAX_TICKETS_PER_USER);
            break;
        }

        printf(CYAN "\n--- Booking Session (Slots left: %d) ---\n" RESET, remainingSlots);

        int routeNo, busType;
        char dateOnly[20], datetime[50];

        showRoutes();
        printf(YELLOW "Select Route Number: " RESET);
        if(scanf("%d", &routeNo) != 1) { while(getchar()!='\n'); continue; }

        struct Bus *b = getBusByNumber(routeNo);
        if (!b) { printf(RED "Route not found\n" RESET); continue; }

        getValidDate(dateOnly);

        int timeChoice;
        printf(YELLOW "Select Travel Time:\n" RESET);
        printf("1. 09:00\n2. 19:00\n3. 22:00\nChoice: "); scanf("%d", &timeChoice);
        char timeStr[6];
        if (timeChoice == 1) strcpy(timeStr, "09:00");
        else if (timeChoice == 2) strcpy(timeStr, "19:00");
        else strcpy(timeStr, "22:00");
        sprintf(datetime, "%s %s", dateOnly, timeStr);

        printf(YELLOW "Select Bus Type:\n" RESET);
        printf("1. AC (36 Seats) - 1400 TK\n2. Non-AC (48 Seats) - 800 TK\nChoice: "); scanf("%d", &busType);

        int seatPrice = (busType == 1) ? 1400 : 800;
        int maxRows = (busType == 1) ? 9 : 12;

        showSeats(b, busType);

        printf(YELLOW "Enter seats to book (space separated, e.g., A1 A2): " RESET);
        char seatInput[256];
        while (getchar() != '\n');
        fgets(seatInput, sizeof(seatInput), stdin);
        seatInput[strcspn(seatInput, "\n")] = 0;

        char seats[50][5];
        int seatCount = 0;
        char *token = strtok(seatInput, " ");
        while (token != NULL && seatCount < 50) {
            strcpy(seats[seatCount], token);
            seatCount++;
            token = strtok(NULL, " ");
        }

        if (seatCount > remainingSlots) {
            printf(RED "Error: You can only book %d more ticket(s).\n" RESET, remainingSlots);
            continue;
        }

        if (seatCount < 1) {
            printf(RED "No seats entered.\n" RESET);
            continue;
        }

        int validR[50], validC[50];
        int validCount = 0;

        for (int i = 0; i < seatCount; i++) {
            char *s = seats[i];
            if (strlen(s) < 2 || strlen(s) > 3) { printf(RED "Invalid format: %s\n" RESET, s); continue; }

            int r = toupper(s[0]) - 'A';
            int c = atoi(s + 1) - 1;

            if (r < 0 || r >= maxRows || c < 0 || c >= COL) {
                printf(RED "Seat %s does not exist for this bus type.\n" RESET, s);
                continue;
            }
            if (b->seat[r][c] == 1) {
                printf(RED "Seat %s already booked.\n" RESET, s);
                continue;
            }

            int duplicate = 0;
            for(int k=0; k<validCount; k++) {
                if(validR[k] == r && validC[k] == c) duplicate = 1;
            }
            if(duplicate) {
                printf(RED "Duplicate seat %s in input.\n" RESET, s);
                continue;
            }

            validR[validCount] = r;
            validC[validCount] = c;
            validCount++;
        }

        if (validCount > remainingSlots) {
            printf(RED "Cannot proceed. You selected %d valid seats, but your remaining quota is %d.\n" RESET, validCount, remainingSlots);
            continue;
        }

        if (validCount == 0) {
            printf(RED "No valid seats selected.\n" RESET);
            continue;
        }

        char pName[50], pPhone[20], bkash[20];
        printf(CYAN "Passenger Name: " RESET); scanf("%s", pName);
        printf(CYAN "Phone: " RESET); scanf("%s", pPhone);
        if (!isValidPhone(pPhone)) {
            printf(RED "Invalid phone!\n" RESET);
            continue;
        }

        int totalPrice = seatPrice * validCount;
        printf(YELLOW "Total Payment: %d TK\n" RESET, totalPrice);
        printf(CYAN "Enter Bkash Number: " RESET); scanf("%s", bkash);
        if (!isValidPhone(bkash)) {
            printf(RED "Invalid Bkash number!\n" RESET);
            continue;
        }

        printf(GREEN "\nBooking Confirmed!\n" RESET);
        for (int i = 0; i < validCount; i++) {
            int r = validR[i];
            int c = validC[i];
            b->seat[r][c] = 1;

            struct Ticket *t = malloc(sizeof(struct Ticket));
            memset(t, 0, sizeof(struct Ticket));
            strcpy(t->passengerName, pName);
            strcpy(t->phone, pPhone);
            t->r = r; t->c = c;
            t->busType = busType;
            sprintf(t->seatLabel, "%c%d", 'A' + r, c + 1);
            strcpy(t->route, b->route);
            strcpy(t->datetime, datetime);
            t->price = seatPrice;
            strcpy(t->username, username);
            t->next = ticketHead; ticketHead = t;

            printf(GREEN "Seat %s booked.\n" RESET, t->seatLabel);

            int dlChoice;
            printf(YELLOW "Download this ticket as file? (1.Yes 2.No): " RESET);
            scanf("%d", &dlChoice);
            if(dlChoice == 1) downloadTicket(t);
        }

        if (countUserTickets(username) < MAX_TICKETS_PER_USER) {
            printf(YELLOW "\nDo you want to book another ticket/route? (y/n): " RESET);
            scanf(" %c", &continueBooking);
        } else {
            printf(RED "Maximum ticket limit reached. Returning to menu.\n" RESET);
            break;
        }
    }
}

void cancelTicket() {
    char username[50];
    printf(CYAN "Login to cancel ticket\n" RESET);
    if (!loginUser(username)) { printf(RED "Login Failed\n" RESET); return; }

    struct Ticket *t = ticketHead;
    struct Ticket *userTickets[50];
    int idx = 0;
    int found = 0;

    printf(CYAN "Your Tickets:\n" RESET);
    while (t) {
        if (strcmp(t->username, username) == 0) {
            printf(YELLOW " %d. " WHITE "Route:%s Date:%s Seat:%s Price:%d\n", idx + 1, t->route, t->datetime, t->seatLabel, t->price);
            userTickets[idx] = t;
            idx++; found = 1;
        }
        t = t->next;
    }
    if (!found) { printf(RED "No tickets found.\n" RESET); return; }

    int choice;
    printf(YELLOW "Select ticket number to cancel: " RESET); scanf("%d", &choice);
    if (choice < 1 || choice > idx) { printf(RED "Invalid choice\n" RESET); return; }

    struct Ticket *target = userTickets[choice - 1];

    struct Bus *b = busHead;
    while (b && strcmp(b->route, target->route) != 0) b = b->next;
    if (b) b->seat[target->r][target->c] = 0;

    struct Ticket *prev = NULL, *curr = ticketHead;
    while (curr && curr != target) { prev = curr; curr = curr->next; }
    if (prev == NULL) ticketHead = ticketHead->next;
    else prev->next = target->next;

    free(target);
    printf(GREEN "Ticket cancelled successfully.\n" RESET);
}

void userPanel() {
    char username[50];
    if (!loginUser(username)) { printf(RED "Login Failed\n" RESET); return; }
    int ch;
    while (1) {
        printf(CYAN "\n--- User Panel (%s) ---\n" RESET, username);
        printf("1. Book Ticket\n");
        printf("2. Cancel Ticket\n");
        printf("3. Back\n");
        printf(YELLOW "Choice: " RESET);
        scanf("%d", &ch);
        if (ch == 1) bookTicket(username);
        else if (ch == 2) cancelTicket();
        else if (ch == 3) return;
    }
}

// ----------------- ADMIN -----------------
int loginAdmin() {
    char u[50], p[50];
    printf(CYAN "Admin Username: " RESET); scanf("%s", u);
    printf(CYAN "Password: " RESET); scanf("%s", p);

    if (strcmp(u, "enaonline") == 0 && strcmp(p, "ena2026") == 0) {
        return 1;
    }
    return 0;
}

void addRoute() {
    struct Bus *b = malloc(sizeof(struct Bus));
    printf(CYAN "Enter Route Name: " RESET); scanf("%s", b->route);
    for (int i = 0; i < 12; i++)
        for (int j = 0; j < COL; j++)
            b->seat[i][j] = 0;
    b->next = busHead; busHead = b;
    printf(GREEN "Route added successfully!\n" RESET);
}

void adminPanel() {
    printf(MAGENTA "\n--- Admin Login ---\n" RESET);
    if (!loginAdmin()) {
        printf(RED "Access Denied! Invalid Admin Credentials.\n" RESET);
        return;
    }

    printf(GREEN "Admin Login Successful!\n" RESET);
    int ch;
    while (1) {
        printf(MAGENTA "\n--- Admin Panel ---\n" RESET);
        printf("1. Add Route\n");
        printf("2. Show Routes\n");
        printf("3. Back\n");
        printf(YELLOW "Choice: " RESET);
        scanf("%d", &ch);
        if (ch == 1) addRoute();
        else if (ch == 2) showRoutes();
        else if (ch == 3) return;
    }
}

// ----------------- INIT -----------------
void initRoutes() {
    char routes[10][50] = {"Dhaka-Chittagong", "Dhaka-Khulna", "Dhaka-Sylhet", "Dhaka-Rajshahi", "Dhaka-Barishal",
                           "Chittagong-CoxsBazar", "Khulna-Jessore", "Sylhet-Moulvibazar", "Rajshahi-Bogra", "Barishal-Patuakhali"};
    for (int k = 0; k < 10; k++) {
        struct Bus *b = malloc(sizeof(struct Bus));
        strcpy(b->route, routes[k]);
        for (int i = 0; i < 12; i++)
            for (int j = 0; j < COL; j++)
                b->seat[i][j] = 0;
        b->next = busHead; busHead = b;
    }
}

// ----------------- MAIN -----------------
int main() {
    initRoutes();
    int ch;
    while (1) {
        printf(MAGENTA "\n============================\n" RESET);
        printf(CYAN "   ONLINE BUS TICKET SYSTEM   \n" RESET);
        printf(MAGENTA "============================\n" RESET);
        printf("1. Register User\n");
        printf("2. Login User\n");
        printf("3. Admin Panel\n");
        printf("4. Exit\n");
        printf(YELLOW "Choice: " RESET);
        scanf("%d", &ch);
        if (ch == 1) registerUser();
        else if (ch == 2) userPanel();
        else if (ch == 3) adminPanel();
        else {
            printf(GREEN "Thank you for using our system!\n" RESET);
            exit(0);
        }
    }
}