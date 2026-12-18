/* 
   LIBRARY MANAGEMENT SYSTEM  (Programming Fundamentals Lab)

   How the program works (in simple words):
   1. The user types his/her name.
   2. A menu is shown: view books, search, issue, return, my books.
   3. If a book is returned after the due date, a penalty is added.
   4. Members and issued books are saved in files, so data is not lost.
   5. The 10 books are always taken from this code (see addStartingBooks).*/

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <time.h>


#define MAX_BOOKS          100
#define MAX_MEMBERS        100
#define MAX_ISSUES         500
#define BOOKS_PER_USER     3      
#define LOAN_DAYS          7      
#define FINE_PER_DAY       10     
#define SECONDS_A_DAY      86400

/* ---------- A book ---------- */
struct Book {
    int  id;
    char title[50];
    char author[50];
    int  year;
    int  quantity;               
    int  available;               
};

/* ---------- A member (user) ---------- */
struct Member {
    int  id;
    char name[50];
    char contact[15];
};

/* ---- One issued book (who took which book, and when) --- */
struct IssueRecord {
    int    bookID;
    int    memberID;
    time_t issueDate;
    time_t dueDate;
    time_t returnDate;
    int    fine;
    int    returned;              
};

/* ----- Lists that keep all data while the program runs ---- */
struct Book        books[MAX_BOOKS];
struct Member      members[MAX_MEMBERS];
struct IssueRecord issues[MAX_ISSUES];
int bookCount = 0, memberCount = 0, issueCount = 0;


/* The person who is using the program now */
int  currentUserID = 0;
char currentUserName[50];


/* ======================= SMALL HELPER FUNCTIONS ======================= */

/* Reads a line of text (spaces are allowed) */
void readLine(char *text, int size) {
    int c;

    text[0] = '\0';
    if (fgets(text, size, stdin) == NULL)
        return;
    if (strchr(text, '\n') == NULL) {         /* the line was longer than the space: */
        while ((c = getchar()) != '\n' && c != EOF)
            ;                                 /* throw the extra letters away */
    }
    text[strcspn(text, "\r\n")] = '\0';    /* remove the Enter key */
}

/* Reads a number (gives 0 if the user types something else) */
int readInt(void) {
    char line[20] = "";
    int number = 0;

    readLine(line, sizeof(line));
    sscanf(line, "%d", &number);
    return number;
}

/* Makes all letters small, so "ATOMIC" and "atomic" become the same */
void toLowerCase(char *source, char *result) {
    int i;
    for (i = 0; source[i] != '\0'; i++)
        result[i] = tolower((unsigned char)source[i]);
    result[i] = '\0';
}

/* Changes a time value into text like 03-12-2026 */
void formatDate(time_t t, char *text) {
    struct tm *info = localtime(&t);
    strftime(text, 20, "%d-%m-%Y", info);
}

/* Counts the days from one time to another.
   A part of a day counts as one full day. */
int daysBetween(time_t from, time_t to) {
    return (to - from + SECONDS_A_DAY - 1) / SECONDS_A_DAY;
}

/* ======================= FILES (SAVE AND LOAD) ======================= */

/* Reads the members and the issued-book records when the program starts */
void loadData(void) {
    FILE *fp;

    fp = fopen("members.dat", "rb");
    if (fp != NULL) {
        memberCount = fread(members, sizeof(struct Member), MAX_MEMBERS, fp);
        fclose(fp);
    }
    fp = fopen("issues.dat", "rb");
    if (fp != NULL) {
        issueCount = fread(issues, sizeof(struct IssueRecord), MAX_ISSUES, fp);
        fclose(fp);
    }
}

/* Writes the members to the file */
void saveMembers(void) {
    FILE *fp = fopen("members.dat", "wb");
    if (fp == NULL) {
        printf("Warning: members.dat could not be saved.\n");
        return;
    }
    fwrite(members, sizeof(struct Member), memberCount, fp);
    fclose(fp);
}

/* Writes the issued-book records to the file */
void saveIssues(void) {
    FILE *fp = fopen("issues.dat", "wb");
    if (fp == NULL) {
        printf("Warning: issues.dat could not be saved.\n");
        return;
    }
    fwrite(issues, sizeof(struct IssueRecord), issueCount, fp);
    fclose(fp);
}

/* ======================= STARTING BOOKS ======================= */

/* Adds one book to the list */
void setBook(int id, char *title, char *author, int year, int quantity) {
    struct Book *b = &books[bookCount];        

    b->id        = id;
    strcpy(b->title, title);
    strcpy(b->author, author);
    b->year      = year;
    b->quantity  = quantity;
    b->available = quantity;                   
    bookCount++;
}

/* Puts the 10 library books in the list (called every time the program starts) */
void addStartingBooks(void) {
    setBook(1,  "The Psychology of Money",                 "Morgan Housel",       2020, 5);
    setBook(2,  "Rich Dad Poor Dad",                       "Robert Kiyosaki",     1997, 4);
    setBook(3,  "The Secret",                              "Rhonda Byrne",        2006, 10);
    setBook(4,  "Beyond Good and Evil",                    "Friedrich Nietzsche", 1886, 7);
    setBook(5,  "Atomic Habits",                           "James Clear",         2018, 6);
    setBook(6,  "How to Win Friends and Influence People", "Dale Carnegie",       1936, 8);
    setBook(7,  "The Art of Seduction",                    "Robert Greene",       2001, 3);
    setBook(8,  "Deep Work",                               "Cal Newport",         2016, 9);
    setBook(9,  "The 7 Habits of Highly Effective People", "Stephen R. Covey",    1989, 5);
    setBook(10, "The Power of Now",                        "Eckhart Tolle",       1997, 7);
}

/* ======================= FINDING THINGS ======================= */

/* Gives a pointer to the book with this ID (NULL if the book is not found) */
struct Book *findBook(int id) {
    int i;
    for (i = 0; i < bookCount; i++) {
        if (books[i].id == id)
            return &books[i];
    }
    return NULL;
}

/* Some copies may be issued already (from earlier runs).
   This takes them away from the available copies. */
void updateAvailableCopies(void) {
    int i;
    struct Book *b;
    for (i = 0; i < issueCount; i++) {
        if (issues[i].returned == 0) {
            b = findBook(issues[i].bookID);
            if (b != NULL)
                b->available--;
        }
    }
}

/* Gives a pointer to the member with this name (NULL if not found).
   Capital and small letters do not matter. */
struct Member *findMember(char *name) {
    char name1[50], name2[50];
    int i;

    toLowerCase(name, name1);
    for (i = 0; i < memberCount; i++) {
        toLowerCase(members[i].name, name2);
        if (strcmp(name1, name2) == 0)
            return &members[i];
    }
    return NULL;
}

/* ======================= USER NAME ======================= */

/* Asks the name of the user. Returns 1 if all is fine, 0 if not. */
int askUserName(void) {
    char name[50], contact[15];
    struct Member *m;

    printf("Welcome to the Library! Please enter your name: ");
    readLine(name, sizeof(name));
    while (strlen(name) == 0) {
        if (feof(stdin))
            return 0;
        printf("Name cannot be empty. Please enter your name: ");
        readLine(name, sizeof(name));
    }

    m = findMember(name);
    if (m != NULL) {
        /* this user is already registered */
        currentUserID = m->id;
        strcpy(currentUserName, m->name);
        printf("Welcome back, %s!\n", currentUserName);
    } else {
        /* new user: register him/her */
        if (memberCount >= MAX_MEMBERS) {
            printf("Sorry, no more members can be added.\n");
            return 0;
        }
        printf("You are new here. Enter your contact number (or press Enter): ");
        readLine(contact, sizeof(contact));

        m = &members[memberCount];             
        m->id = memberCount + 1;
        strcpy(m->name, name);
        strcpy(m->contact, contact);
        currentUserID = m->id;
        strcpy(currentUserName, name);
        memberCount++;
        saveMembers();
        printf("Welcome, %s! You are registered now.\n", currentUserName);
    }

    printf("\nRules: you can issue %d books for %d days.\n", BOOKS_PER_USER, LOAN_DAYS);
    printf("Penalty for late return: Rs. %d per day.\n", FINE_PER_DAY);
    return 1;
}

/* ======================= VIEW AND SEARCH BOOKS ======================= */

/* Prints one book in a row */
void printBook(struct Book *b) {
    printf("%-5d %-42s %-20s %-6d %-6d\n", b->id, b->title,
           b->author, b->year, b->available);
}

/* Prints the heading of the book table */
void printBookHeading(void) {
    printf("\n%-5s %-42s %-20s %-6s %-6s\n", "ID", "Title", "Author", "Year", "Avail");
    printf("-----------------------------------------------------------------------------------\n");
}

/* Shows all books */
void viewBooks(void) {
    int i;

    printBookHeading();
    for (i = 0; i < bookCount; i++)
        printBook(&books[i]);
    printf("\n(Avail = copies that you can issue now)\n");
}

/* Searches a book by title or author.
   - Capital or small letters do not matter.
   - A part of a word is enough ("habit" finds "Atomic Habits").
   - You can type several words in any order ("influence people win").
   A book is shown if ALL typed words are found in its title or author. */
void searchBook(void) {
    char text[50], words[50], lowerText[50], lowerTitle[50], lowerAuthor[50], both[110];
    char *word;
    int i, found = 0, allFound;

    printf("Enter a title or author name (any letters, a part of the word is fine): ");
    readLine(text, sizeof(text));
    toLowerCase(text, lowerText);

    /* if the user typed only spaces, there is nothing to search */
    strcpy(words, lowerText);
    if (strtok(words, " ") == NULL) {
        printf("Please type something to search.\n");
        return;
    }

    for (i = 0; i < bookCount; i++) {
        toLowerCase(books[i].title, lowerTitle);
        toLowerCase(books[i].author, lowerAuthor);
        sprintf(both, "%s %s", lowerTitle, lowerAuthor);  

        /* check every typed word one by one */
        allFound = 1;
        strcpy(words, lowerText);
        word = strtok(words, " ");
        while (word != NULL) {
            if (strstr(both, word) == NULL)
                allFound = 0;
            word = strtok(NULL, " ");
        }

        if (allFound == 1) {
            if (found == 0)
                printBookHeading();
            printBook(&books[i]);
            found = 1;
        }
    }
    if (found == 0)
        printf("No book found. Try fewer or shorter words, or choose 1 to see all books.\n");
}

/* ======================= ISSUE AND RETURN ======================= */

/* Issues a book to the current user */
void issueBook(void) {
    int bookID, i, myBooks = 0;
    char issueText[20], dueText[20];
    struct Book *b;
    struct IssueRecord *rec;
    time_t now;

    if (issueCount >= MAX_ISSUES) {
        printf("The record list is full.\n");
        return;
    }

    /* count the books that this user has not returned yet */
    for (i = 0; i < issueCount; i++) {
        if (issues[i].memberID == currentUserID && issues[i].returned == 0)
            myBooks++;
    }
    if (myBooks >= BOOKS_PER_USER) {
        printf("You already have %d books. Please return one first.\n", BOOKS_PER_USER);
        return;
    }

    printf("Enter the ID of the book you want (enter numbers only): ");
    bookID = readInt();
    b = findBook(bookID);
    if (b == NULL) {
        printf("Book not found. Check the ID with option 1 or 2.\n");
        return;
    }
    if (b->available == 0) {
        printf("Sorry, all copies of this book are issued to others.\n");
        return;
    }

    /* a user cannot issue the same book twice */
    for (i = 0; i < issueCount; i++) {
        if (issues[i].memberID == currentUserID && issues[i].bookID == bookID
            && issues[i].returned == 0) {
            printf("You have already issued this book.\n");
            return;
        }
    }

    /* make a new record */
    now = time(NULL);
    rec = &issues[issueCount];     /* pointer to the new empty record */
    rec->bookID     = bookID;
    rec->memberID   = currentUserID;
    rec->issueDate  = now;
    rec->dueDate    = now + LOAN_DAYS * SECONDS_A_DAY;
    rec->returnDate = 0;
    rec->fine       = 0;
    rec->returned   = 0;

    formatDate(rec->issueDate, issueText);
    formatDate(rec->dueDate, dueText);
    issueCount++;

    b->available--;                /* one copy leaves the shelf */
    saveIssues();

    printf("\nBook issued: %s\n", b->title);
    printf("Issue date: %s    Return before: %s\n", issueText, dueText);
    printf("After this date the penalty is Rs. %d per day.\n", FINE_PER_DAY);
}

/* Shows the books that the current user has issued and not returned.
   Gives back how many books there are. */
int showMyBooks(void) {
    int i, days, count = 0;
    char dueText[20];
    struct Book *b;
    struct IssueRecord *rec;
    time_t now = time(NULL);

    for (i = 0; i < issueCount; i++) {
        rec = &issues[i];                  /* pointer to the record number i */
        if (rec->memberID == currentUserID && rec->returned == 0) {

            b = findBook(rec->bookID);
            if (b == NULL)
                continue;                  /* record of an unknown book: skip it */

            if (count == 0) {
                printf("\n%-5s %-42s %-12s %s\n", "ID", "Title", "Due date", "Status");
                printf("-----------------------------------------------------------------------------------\n");
            }
            formatDate(rec->dueDate, dueText);

            if (now > rec->dueDate) {
                /* the book is late */
                days = daysBetween(rec->dueDate, now);
                printf("%-5d %-42s %-12s LATE by %d day(s), penalty Rs. %d\n",
                       rec->bookID, b->title, dueText, days, days * FINE_PER_DAY);
            } else {
                /* the book is not late */
                days = daysBetween(now, rec->dueDate);
                printf("%-5d %-42s %-12s %d day(s) left\n",
                       rec->bookID, b->title, dueText, days);
            }
            count++;
        }
    }

    if (count == 0)
        printf("You have no issued books.\n");
    return count;
}

/* Returns a book and calculates the penalty if it is late */
void returnBook(void) {
    int bookID, i, days;
    struct IssueRecord *found = NULL;
    struct Book *b;
    time_t now;

    if (showMyBooks() == 0)
        return;

    printf("\nEnter the ID of the book you want to return (enter numbers only): ");
    bookID = readInt();

    /* find the record of this user for this book */
    for (i = 0; i < issueCount; i++) {
        if (issues[i].memberID == currentUserID && issues[i].bookID == bookID
            && issues[i].returned == 0) {
            found = &issues[i];
        }
    }
    if (found == NULL) {
        printf("You have not issued a book with this ID.\n");
        return;
    }

    now = time(NULL);
    found->returnDate = now;
    found->returned   = 1;

    if (now > found->dueDate) {
        /* late return: penalty = late days x Rs. 10 */
        days = daysBetween(found->dueDate, now);
        found->fine = days * FINE_PER_DAY;
        printf("\nYou returned the book %d day(s) late.\n", days);
        printf("Penalty: %d x Rs. %d = Rs. %d. Please pay it at the library desk.\n",
               days, FINE_PER_DAY, found->fine);
    } else {
        printf("\nThank you! You returned the book on time. No penalty.\n");
    }

    b = findBook(bookID);
    if (b != NULL)
        b->available++;           
    saveIssues();
}

/* ======================= MENU ======================= */

/* Shows the menu */
void showMenu(void) {
    printf("\n========== LIBRARY MENU (%s) ==========\n", currentUserName);
    printf(" 1. View all books\n");
    printf(" 2. Search a book\n");
    printf(" 3. Issue a book\n");
    printf(" 4. Return a book\n");
    printf(" 5. My issued books\n");
    printf(" 0. Exit\n");
    printf("=========================================\n");
    printf("Enter your choice (enter numbers only): ");
}

/* Asks "continue?" and gives 1 for yes, 0 for no */
int askContinue(void) {
    char answer[10];

    printf("\nDo you want to continue? (y/n): ");
    readLine(answer, sizeof(answer));
    while (answer[0] != 'y' && answer[0] != 'Y' && answer[0] != 'n' && answer[0] != 'N') {
        if (feof(stdin))
            return 0;
        printf("Please type y or n: ");
        readLine(answer, sizeof(answer));
    }

    if (answer[0] == 'y' || answer[0] == 'Y')
        return 1;
    return 0;
}

/* ======================= MAIN ======================= */

int main(void) {
    int choice;

    addStartingBooks();                 
    loadData();                          
    updateAvailableCopies();             

    if (askUserName() == 0)              
        return 0;

    do {
        showMenu();
        choice = readInt();

        if (choice == 1)      viewBooks();
        else if (choice == 2) searchBook();
        else if (choice == 3) issueBook();
        else if (choice == 4) returnBook();
        else if (choice == 5) showMyBooks();
        else if (choice != 0) printf("Invalid choice. Please try again.\n");

        /* after each work, ask before showing the menu again */
        if (choice != 0 && askContinue() == 0)
            choice = 0;

    } while (choice != 0);

    printf("Thank you, %s. Goodbye!\n", currentUserName);
    return 0;
}
