/*
 * Student Record System
 * A beginner-friendly mini project in C.
 *
 * Features: add, display, search, update and delete student records.
 * Records are saved to "students.txt" so they are still there next time.
 *
 * Concepts used: structs, arrays, functions, loops, switch,
 *                file handling, and safe input with fgets().
 */

#include <stdio.h>
#include <string.h>

#define MAX_STUDENTS 100
#define NAME_LEN 50
#define FILE_NAME "students.txt"

/* A struct groups related data about one student */
struct Student {
    int roll;
    char name[NAME_LEN];
    float marks;
};

struct Student students[MAX_STUDENTS];  /* array that holds all records */
int count = 0;                          /* how many students are stored */

/* ---------- Input helpers ---------- */

/* Read a whole line, remove the trailing newline */
void readLine(char *buffer, int size) {
    if (fgets(buffer, size, stdin) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
    } else {
        buffer[0] = '\0';
    }
}

/* Keep asking until the user types a valid whole number */
int readInt(const char *prompt) {
    char line[100];
    int value;
    while (1) {
        printf("%s", prompt);
        readLine(line, sizeof(line));
        if (sscanf(line, "%d", &value) == 1) {
            return value;
        }
        printf("  Invalid input. Please enter a number.\n");
    }
}

/* Keep asking until the user types a valid marks value (0 to 100) */
float readMarks(const char *prompt) {
    char line[100];
    float value;
    while (1) {
        printf("%s", prompt);
        readLine(line, sizeof(line));
        if (sscanf(line, "%f", &value) == 1 && value >= 0 && value <= 100) {
            return value;
        }
        printf("  Invalid marks. Enter a number from 0 to 100.\n");
    }
}

/* ---------- Helper to find a student ---------- */

/* Returns the array position of a roll number, or -1 if not found */
int findStudent(int roll) {
    int i;
    for (i = 0; i < count; i++) {
        if (students[i].roll == roll) {
            return i;
        }
    }
    return -1;
}

/* ---------- File handling ---------- */

void saveToFile(void) {
    FILE *fp = fopen(FILE_NAME, "w");
    int i;
    if (fp == NULL) {
        printf("  Error: could not save to file.\n");
        return;
    }
    for (i = 0; i < count; i++) {
        fprintf(fp, "%d\n%s\n%.2f\n",
                students[i].roll, students[i].name, students[i].marks);
    }
    fclose(fp);
}

void loadFromFile(void) {
    FILE *fp = fopen(FILE_NAME, "r");
    if (fp == NULL) {
        return;  /* no file yet: first run, nothing to load */
    }
    while (count < MAX_STUDENTS &&
           fscanf(fp, "%d %49[^\n] %f",
                  &students[count].roll,
                  students[count].name,
                  &students[count].marks) == 3) {
        count++;
    }
    fclose(fp);
}

/* ---------- Main features ---------- */

void addStudent(void) {
    struct Student s;

    if (count >= MAX_STUDENTS) {
        printf("  Record list is full.\n");
        return;
    }

    s.roll = readInt("Enter roll number: ");
    if (findStudent(s.roll) != -1) {
        printf("  A student with this roll number already exists.\n");
        return;
    }

    printf("Enter name: ");
    readLine(s.name, NAME_LEN);
    if (strlen(s.name) == 0) {
        printf("  Name cannot be empty.\n");
        return;
    }

    s.marks = readMarks("Enter marks (0-100): ");

    students[count] = s;
    count++;
    saveToFile();
    printf("  Student added successfully.\n");
}

void displayAll(void) {
    int i;
    if (count == 0) {
        printf("  No records to show.\n");
        return;
    }
    printf("\n%-10s %-25s %-8s\n", "Roll No", "Name", "Marks");
    printf("---------------------------------------------\n");
    for (i = 0; i < count; i++) {
        printf("%-10d %-25s %-8.2f\n",
               students[i].roll, students[i].name, students[i].marks);
    }
}

void searchStudent(void) {
    int roll = readInt("Enter roll number to search: ");
    int pos = findStudent(roll);
    if (pos == -1) {
        printf("  Student not found.\n");
        return;
    }
    printf("\n  Roll No : %d\n", students[pos].roll);
    printf("  Name    : %s\n", students[pos].name);
    printf("  Marks   : %.2f\n", students[pos].marks);
}

void updateStudent(void) {
    int roll = readInt("Enter roll number to update: ");
    int pos = findStudent(roll);
    char newName[NAME_LEN];

    if (pos == -1) {
        printf("  Student not found.\n");
        return;
    }

    printf("Enter new name (press Enter to keep \"%s\"): ", students[pos].name);
    readLine(newName, NAME_LEN);
    if (strlen(newName) > 0) {
        strcpy(students[pos].name, newName);
    }
    students[pos].marks = readMarks("Enter new marks (0-100): ");

    saveToFile();
    printf("  Record updated.\n");
}

void deleteStudent(void) {
    int roll = readInt("Enter roll number to delete: ");
    int pos = findStudent(roll);
    int i;

    if (pos == -1) {
        printf("  Student not found.\n");
        return;
    }

    /* Shift every later record one place to the left */
    for (i = pos; i < count - 1; i++) {
        students[i] = students[i + 1];
    }
    count--;
    saveToFile();
    printf("  Record deleted.\n");
}

/* ---------- Program starts here ---------- */

int main(void) {
    int choice;

    loadFromFile();

    do {
        printf("\n===== STUDENT RECORD SYSTEM =====\n");
        printf("1. Add student\n");
        printf("2. Display all students\n");
        printf("3. Search student\n");
        printf("4. Update student\n");
        printf("5. Delete student\n");
        printf("0. Exit\n");
        choice = readInt("Enter your choice: ");

        switch (choice) {
            case 1: addStudent();    break;
            case 2: displayAll();    break;
            case 3: searchStudent(); break;
            case 4: updateStudent(); break;
            case 5: deleteStudent(); break;
            case 0: printf("Goodbye!\n"); break;
            default: printf("  Invalid choice. Try again.\n");
        }
    } while (choice != 0);

    return 0;
}
