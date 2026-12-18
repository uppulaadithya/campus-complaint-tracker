#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_COMPLAINTS 200
#define DATA_FILE "complaints_c061.dat"

typedef enum {
    CAT_WATER = 1,
    CAT_POWER = 2,
    CAT_WIFI = 3,
    CAT_FOOD = 4
} Category;

typedef enum {
    STATUS_OPEN = 0,
    STATUS_IN_PROGRESS = 1,
    STATUS_RESOLVED = 2
} Status;

typedef struct {
    int complaint_no;
    char student_name[60];
    char room_no[20];
    Category category;
    char description[160];
    Status status;
    int days_taken; /* Valid when status == STATUS_RESOLVED */
} Complaint;

static Complaint complaints[MAX_COMPLAINTS];
static int complaint_count = 0;
static int next_complaint_no = 1001;

static const char *category_name(Category c) {
    switch (c) {
        case CAT_WATER: return "Water";
        case CAT_POWER: return "Power";
        case CAT_WIFI:  return "Wi-Fi";
        case CAT_FOOD:  return "Food";
        default:        return "Unknown";
    }
}

static const char *status_name(Status s) {
    switch (s) {
        case STATUS_OPEN:        return "Open";
        case STATUS_IN_PROGRESS: return "In Progress";
        case STATUS_RESOLVED:    return "Resolved";
        default:                 return "Unknown";
    }
}

static void clear_input_buffer(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* discard */
    }
}

static void read_line(char *buf, size_t size) {
    if (fgets(buf, (int)size, stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';
        }
    } else {
        buf[0] = '\0';
    }
}

static int read_int(const char *prompt) {
    int value;
    while (1) {
        printf("%s", prompt);
        if (scanf("%d", &value) == 1) {
            clear_input_buffer();
            return value;
        }
        clear_input_buffer();
        printf("Invalid input. Please enter a whole number.\n");
    }
}

static void save_data(void) {
    FILE *fp = fopen(DATA_FILE, "wb");
    if (!fp) {
        printf("Warning: Could not save data to %s\n", DATA_FILE);
        return;
    }
    fwrite(&next_complaint_no, sizeof(int), 1, fp);
    fwrite(&complaint_count, sizeof(int), 1, fp);
    if (complaint_count > 0) {
        fwrite(complaints, sizeof(Complaint), (size_t)complaint_count, fp);
    }
    fclose(fp);
}

static void load_data(void) {
    FILE *fp = fopen(DATA_FILE, "rb");
    if (!fp) {
        return;
    }
    if (fread(&next_complaint_no, sizeof(int), 1, fp) != 1 ||
        fread(&complaint_count, sizeof(int), 1, fp) != 1) {
        complaint_count = 0;
        next_complaint_no = 1001;
        fclose(fp);
        return;
    }
    if (complaint_count < 0 || complaint_count > MAX_COMPLAINTS) {
        complaint_count = 0;
    } else if (complaint_count > 0) {
        size_t read_items = fread(complaints, sizeof(Complaint), (size_t)complaint_count, fp);
        complaint_count = (int)read_items;
    }
    fclose(fp);
}

static int find_complaint_index(int complaint_no) {
    for (int i = 0; i < complaint_count; i++) {
        if (complaints[i].complaint_no == complaint_no) {
            return i;
        }
    }
    return -1;
}

static void print_complaint_detail(const Complaint *c) {
    printf("\n--------------------------------------------------\n");
    printf("Complaint No : #%d\n", c->complaint_no);
    printf("Student Name : %s\n", c->student_name);
    printf("Room / Block : %s\n", c->room_no);
    printf("Category     : %s\n", category_name(c->category));
    printf("Status       : %s\n", status_name(c->status));
    if (c->status == STATUS_RESOLVED) {
        printf("Days Taken   : %d day(s)\n", c->days_taken);
    }
    printf("Description  : %s\n", c->description);
    printf("--------------------------------------------------\n");
}

static void register_complaint(void) {
    if (complaint_count >= MAX_COMPLAINTS) {
        printf("Complaint capacity full (%d max).\n", MAX_COMPLAINTS);
        return;
    }

    Complaint c;
    c.complaint_no = next_complaint_no++;
    c.status = STATUS_OPEN;
    c.days_taken = -1;

    printf("\n--- Register New Complaint ---\n");
    printf("Student Name: ");
    read_line(c.student_name, sizeof(c.student_name));

    printf("Room / Hostel Block: ");
    read_line(c.room_no, sizeof(c.room_no));

    int cat = 0;
    while (cat < 1 || cat > 4) {
        printf("Select Category (1. Water, 2. Power, 3. Wi-Fi, 4. Food): ");
        cat = read_int("");
        if (cat < 1 || cat > 4) {
            printf("Choose between 1 and 4.\n");
        }
    }
    c.category = (Category)cat;

    printf("Issue Description: ");
    read_line(c.description, sizeof(c.description));

    complaints[complaint_count++] = c;
    save_data();

    printf("\nComplaint registered successfully!\n");
    printf("Your Complaint Number is: #%d\n", c.complaint_no);
}

static void update_status(void) {
    if (complaint_count == 0) {
        printf("No complaints registered yet.\n");
        return;
    }

    int num = read_int("\nEnter Complaint Number to update: ");
    int idx = find_complaint_index(num);
    if (idx == -1) {
        printf("Complaint #%d not found.\n", num);
        return;
    }

    Complaint *c = &complaints[idx];
    print_complaint_detail(c);

    int st = -1;
    while (st < 0 || st > 2) {
        printf("New Status (0. Open, 1. In Progress, 2. Resolved): ");
        st = read_int("");
        if (st < 0 || st > 2) {
            printf("Enter 0, 1, or 2.\n");
        }
    }

    c->status = (Status)st;
    if (c->status == STATUS_RESOLVED) {
        int days = -1;
        while (days < 0) {
            days = read_int("Enter number of days taken to resolve (0 or more): ");
            if (days < 0) {
                printf("Days cannot be negative.\n");
            }
        }
        c->days_taken = days;
    } else {
        c->days_taken = -1;
    }

    save_data();
    printf("Status updated to %s.\n", status_name(c->status));
}

static void check_complaint(void) {
    if (complaint_count == 0) {
        printf("No complaints registered yet.\n");
        return;
    }

    int num = read_int("\nEnter Complaint Number to check: ");
    int idx = find_complaint_index(num);
    if (idx == -1) {
        printf("Complaint #%d not found.\n", num);
        return;
    }

    print_complaint_detail(&complaints[idx]);
}

static void list_all_complaints(void) {
    if (complaint_count == 0) {
        printf("\nNo complaints on record.\n");
        return;
    }

    printf("\n%-8s %-18s %-10s %-12s %-8s\n",
           "No.", "Category", "Status", "Days Taken", "Room");
    printf("----------------------------------------------------------------\n");
    for (int i = 0; i < complaint_count; i++) {
        char days_buf[16];
        if (complaints[i].status == STATUS_RESOLVED) {
            snprintf(days_buf, sizeof(days_buf), "%d", complaints[i].days_taken);
        } else {
            snprintf(days_buf, sizeof(days_buf), "-");
        }
        printf("#%-7d %-18s %-10s %-12s %-8s\n",
               complaints[i].complaint_no,
               category_name(complaints[i].category),
               status_name(complaints[i].status),
               days_buf,
               complaints[i].room_no);
    }
}

static void show_resolution_averages(void) {
    int total_by_cat[5] = {0};
    int resolved_by_cat[5] = {0};
    int days_sum_by_cat[5] = {0};

    for (int i = 0; i < complaint_count; i++) {
        int cat = (int)complaints[i].category;
        if (cat >= 1 && cat <= 4) {
            total_by_cat[cat]++;
            if (complaints[i].status == STATUS_RESOLVED && complaints[i].days_taken >= 0) {
                resolved_by_cat[cat]++;
                days_sum_by_cat[cat] += complaints[i].days_taken;
            }
        }
    }

    printf("\n=== Average Days Taken to Solve by Complaint Type ===\n");
    printf("%-12s %-10s %-10s %-18s\n",
           "Type", "Total", "Resolved", "Avg Days to Solve");
    printf("--------------------------------------------------------\n");

    for (int cat = 1; cat <= 4; cat++) {
        if (resolved_by_cat[cat] > 0) {
            double avg = (double)days_sum_by_cat[cat] / (double)resolved_by_cat[cat];
            printf("%-12s %-10d %-10d %.2f days\n",
                   category_name((Category)cat),
                   total_by_cat[cat],
                   resolved_by_cat[cat],
                   avg);
        } else {
            printf("%-12s %-10d %-10d N/A (no resolved)\n",
                   category_name((Category)cat),
                   total_by_cat[cat],
                   resolved_by_cat[cat]);
        }
    }
}

int main(void) {
    load_data();

    printf("==================================================\n");
    printf("  Project C-061 | Batch B-29\n");
    printf("  Student Complaint & Resolution Tracker\n");
    printf("==================================================\n");

    while (1) {
        printf("\n1. Register Complaint (Student)\n");
        printf("2. Update Complaint Status (Staff)\n");
        printf("3. Check Complaint by Number (Everyone)\n");
        printf("4. View All Complaints\n");
        printf("5. Average Resolution Days by Type\n");
        printf("6. Exit\n");

        int choice = read_int("Enter choice: ");
        switch (choice) {
            case 1:
                register_complaint();
                break;
            case 2:
                update_status();
                break;
            case 3:
                check_complaint();
                break;
            case 4:
                list_all_complaints();
                break;
            case 5:
                show_resolution_averages();
                break;
            case 6:
                save_data();
                printf("Saved and exiting. Good luck for Review 0!\n");
                return 0;
            default:
                printf("Invalid option. Choose 1 to 6.\n");
                break;
        }
    }
}
