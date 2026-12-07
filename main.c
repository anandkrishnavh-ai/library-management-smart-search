#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <mysql/mysql.h>

#define MAX_BOOKS 100
#define MAX_GRAPH 100
#define MAX_TITLE 100
#define MAX_AUTHOR 100
#define MAX_CATEGORY 50
#define MAX_MEMBER_NAME 100
#define MAX_EMAIL 100
#define MAX_PHONE 20

/* ============================================================
   DATA STRUCTURES
   ============================================================ */

struct Book
{
    int id;
    char title[MAX_TITLE];
    char author[MAX_AUTHOR];
    char category[MAX_CATEGORY];
    int available;
    double purchasePrice;
};

struct Node
{
    struct Book book;
    struct Node *next;
};

struct Member
{
    int id;
    char name[MAX_MEMBER_NAME];
    char email[MAX_EMAIL];
    char phone[MAX_PHONE];
};

struct MemberNode
{
    struct Member member;
    struct MemberNode *next;
};

struct StackNode
{
    int data;
    struct StackNode *next;
};

struct QueueNode
{
    int data;
    struct QueueNode *next;
};

struct Reservation
{
    int memberId;
    char memberName[MAX_MEMBER_NAME];
    int bookId;
};

struct ReservationNode
{
    struct Reservation reservation;
    struct ReservationNode *next;
};

struct IssueRecord
{
    int issueId;
    int memberId;
    int bookId;
    char issueDate[20];
    char returnDate[20];
    int active;
    struct IssueRecord *next;
};

/* Binary Search Tree node */
struct TreeNode
{
    struct Book book;
    struct TreeNode *left;
    struct TreeNode *right;
};

/* ============================================================
   INPUT HELPERS
   ============================================================ */

void clearInputBuffer(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
    {
    }
}

void readLine(char *text, int size)
{
    if (fgets(text, size, stdin) != NULL)
    {
        text[strcspn(text, "\n")] = '\0';
    }
}

void pauseScreen(void)
{
    printf("\nPress Enter to continue...");
    clearInputBuffer();
}

void printSeparator(void)
{
    printf("\n===============================================\n");
}

/* ============================================================
   COMMON HELPERS
   ============================================================ */

struct Node *findBook(struct Node *head, int bookId)
{
    struct Node *temp = head;

    while (temp != NULL)
    {
        if (temp->book.id == bookId)
            return temp;
        temp = temp->next;
    }

    return NULL;
}

struct MemberNode *findMember(struct MemberNode *head, int memberId)
{
    struct MemberNode *temp = head;

    while (temp != NULL)
    {
        if (temp->member.id == memberId)
            return temp;
        temp = temp->next;
    }

    return NULL;
}

void printBook(struct Book *book)
{
    printf("\nBook ID     : %d\n", book->id);
    printf("Title       : %s\n", book->title);
    printf("Author      : %s\n", book->author);
    printf("Category    : %s\n", book->category);
    printf("Purchase Price: Rs. %.2f\n", book->purchasePrice);
    printf("Availability: %s\n",
           book->available ? "Available" : "Issued");
}

/* Case-insensitive substring search. */
int containsIgnoreCase(const char *text, const char *keyword)
{
    size_t i, j;
    size_t textLen = strlen(text);
    size_t keyLen = strlen(keyword);

    if (keyLen == 0)
        return 1;

    if (keyLen > textLen)
        return 0;

    for (i = 0; i <= textLen - keyLen; i++)
    {
        for (j = 0; j < keyLen; j++)
        {
            if (tolower((unsigned char)text[i + j]) !=
                tolower((unsigned char)keyword[j]))
            {
                break;
            }
        }

        if (j == keyLen)
            return 1;
    }

    return 0;
}

/* ============================================================
   BOOK LINKED LIST
   ============================================================ */

void insertBook(struct Node **head, MYSQL *conn)
{
    struct Node *newNode;
    char titleEscaped[200];
    char authorEscaped[200];
    char categoryEscaped[100];
    char query[700];

    newNode = malloc(sizeof(struct Node));
    if (newNode == NULL)
    {
        printf("Memory allocation failed.\n");
        return;
    }

    printf("\nEnter Book ID: ");
    scanf("%d", &newNode->book.id);
    clearInputBuffer();

    if (findBook(*head, newNode->book.id) != NULL)
    {
        printf("\nBook ID already exists.\n");
        free(newNode);
        return;
    }

    printf("Enter Book Title: ");
    readLine(newNode->book.title, sizeof(newNode->book.title));

    printf("Enter Author: ");
    readLine(newNode->book.author, sizeof(newNode->book.author));

    printf("Enter Category: ");
    readLine(newNode->book.category, sizeof(newNode->book.category));

    printf("Enter Purchase Price (rupees): ");
    if (scanf("%lf", &newNode->book.purchasePrice) != 1 ||
        newNode->book.purchasePrice <= 0.0)
    {
        clearInputBuffer();
        printf("\nInvalid purchase price. It must be greater than zero.\n");
        free(newNode);
        return;
    }
    clearInputBuffer();

    newNode->book.available = 1;

    if (conn != NULL)
    {
        mysql_real_escape_string(conn, titleEscaped,
                                 newNode->book.title,
                                 strlen(newNode->book.title));
        mysql_real_escape_string(conn, authorEscaped,
                                 newNode->book.author,
                                 strlen(newNode->book.author));
        mysql_real_escape_string(conn, categoryEscaped,
                                 newNode->book.category,
                                 strlen(newNode->book.category));

        snprintf(query, sizeof(query),
                 "INSERT INTO books "
                 "(book_id,title,author,category,availability,purchase_price) "
                 "VALUES (%d,'%s','%s','%s','Available',%.2f)",
                 newNode->book.id, titleEscaped,
                 authorEscaped, categoryEscaped, newNode->book.purchasePrice);

        if (mysql_query(conn, query) != 0)
        {
            printf("\nDatabase insertion failed: %s\n", mysql_error(conn));
            free(newNode);
            return;
        }
    }

    newNode->next = *head;
    *head = newNode;

    printf("\nBook added successfully.\n");
}

void displayBooks(struct Node *head)
{
    struct Node *temp = head;

    if (head == NULL)
    {
        printf("\nNo books available.\n");
        return;
    }

    printf("\n========== BOOK LIST ==========\n");

    while (temp != NULL)
    {
        printBook(&temp->book);
        temp = temp->next;
    }

    printf("\n===============================\n");
}

void deleteBook(struct Node **head, MYSQL *conn)
{
    int id;
    char query[200];
    struct Node *temp = *head;
    struct Node *prev = NULL;

    printf("\nEnter Book ID to delete: ");
    scanf("%d", &id);

    while (temp != NULL && temp->book.id != id)
    {
        prev = temp;
        temp = temp->next;
    }

    if (temp == NULL)
    {
        printf("\nBook not found.\n");
        return;
    }

    if (conn != NULL)
    {
        snprintf(query, sizeof(query),
                 "DELETE FROM books WHERE book_id=%d", id);

        if (mysql_query(conn, query) != 0)
        {
            printf("\nDatabase deletion failed: %s\n", mysql_error(conn));
            return;
        }
    }

    if (prev == NULL)
        *head = temp->next;
    else
        prev->next = temp->next;

    free(temp);
    printf("\nBook deleted successfully.\n");
}

/* ============================================================
   MYSQL -> BOOK LINKED LIST
   ============================================================ */

void loadBooksFromDatabase(struct Node **head, MYSQL *conn)
{
    MYSQL_RES *result;
    MYSQL_ROW row;

    if (mysql_query(conn,
                    "SELECT book_id,title,author,category,availability,purchase_price FROM books") != 0)
    {
        printf("Failed to load books: %s\n", mysql_error(conn));
        return;
    }

    result = mysql_store_result(conn);
    if (result == NULL)
    {
        printf("Failed to retrieve books: %s\n", mysql_error(conn));
        return;
    }

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        struct Node *newNode = malloc(sizeof(struct Node));

        if (newNode == NULL)
        {
            printf("Memory allocation failed while loading books.\n");
            mysql_free_result(result);
            return;
        }

        newNode->book.id = atoi(row[0]);
        snprintf(newNode->book.title, sizeof(newNode->book.title), "%s",
                 row[1] ? row[1] : "");
        snprintf(newNode->book.author, sizeof(newNode->book.author), "%s",
                 row[2] ? row[2] : "");
        snprintf(newNode->book.category, sizeof(newNode->book.category), "%s",
                 row[3] ? row[3] : "");
        newNode->book.available =
            (row[4] != NULL && strcmp(row[4], "Available") == 0);
        newNode->book.purchasePrice = row[5] ? atof(row[5]) : 0.0;

        newNode->next = *head;
        *head = newNode;
    }

    mysql_free_result(result);
    printf("Books loaded from MySQL successfully!\n");
}

/* ============================================================
   MEMBER LINKED LIST
   ============================================================ */

void loadMembersFromDatabase(struct MemberNode **head, MYSQL *conn)
{
    MYSQL_RES *result;
    MYSQL_ROW row;

    if (mysql_query(conn,
                    "SELECT member_id,member_name,email,phone FROM members") != 0)
    {
        printf("Failed to load members: %s\n", mysql_error(conn));
        return;
    }

    result = mysql_store_result(conn);
    if (result == NULL)
    {
        printf("Failed to retrieve members: %s\n", mysql_error(conn));
        return;
    }

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        struct MemberNode *newNode = malloc(sizeof(struct MemberNode));

        if (newNode == NULL)
        {
            printf("Memory allocation failed while loading members.\n");
            mysql_free_result(result);
            return;
        }

        newNode->member.id = atoi(row[0]);
        snprintf(newNode->member.name, sizeof(newNode->member.name), "%s",
                 row[1] ? row[1] : "");
        snprintf(newNode->member.email, sizeof(newNode->member.email), "%s",
                 row[2] ? row[2] : "");
        snprintf(newNode->member.phone, sizeof(newNode->member.phone), "%s",
                 row[3] ? row[3] : "");

        newNode->next = *head;
        *head = newNode;
    }

    mysql_free_result(result);
    printf("Members loaded from MySQL successfully!\n");
}


/* ============================================================
   MYSQL -> ISSUE RECORD LINKED LIST
   ============================================================ */

void loadIssuesFromDatabase(struct IssueRecord **head, MYSQL *conn)
{
    MYSQL_RES *result;
    MYSQL_ROW row;

    if (mysql_query(conn,
                    "SELECT issue_id, member_id, book_id, "
                    "DATE_FORMAT(issue_date, '%d-%m-%Y'), "
                    "COALESCE(DATE_FORMAT(return_date, '%d-%m-%Y'), ''), "
                    "status FROM issue_records ORDER BY issue_id DESC") != 0)
    {
        printf("Failed to load issue records: %s\n", mysql_error(conn));
        return;
    }

    result = mysql_store_result(conn);
    if (result == NULL)
    {
        printf("Failed to retrieve issue records: %s\n", mysql_error(conn));
        return;
    }

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        struct IssueRecord *record = malloc(sizeof(struct IssueRecord));

        if (record == NULL)
        {
            printf("Memory allocation failed while loading issue records.\n");
            mysql_free_result(result);
            return;
        }

        record->issueId = atoi(row[0]);
        record->memberId = atoi(row[1]);
        record->bookId = atoi(row[2]);

        snprintf(record->issueDate, sizeof(record->issueDate), "%s",
                 row[3] ? row[3] : "");
        snprintf(record->returnDate, sizeof(record->returnDate), "%s",
                 row[4] ? row[4] : "");

        record->active = (row[5] != NULL && strcmp(row[5], "Issued") == 0);

        record->next = *head;
        *head = record;
    }

    mysql_free_result(result);
    printf("Issue records loaded from MySQL successfully!\n");
}


void addMember(struct MemberNode **head, MYSQL *conn)
{
    struct MemberNode *newNode = malloc(sizeof(struct MemberNode));
    char nameEscaped[200];
    char emailEscaped[200];
    char phoneEscaped[50];
    char query[700];

    if (newNode == NULL)
    {
        printf("Memory allocation failed.\n");
        return;
    }

    printf("\nEnter Member ID: ");
    scanf("%d", &newNode->member.id);
    clearInputBuffer();

    if (findMember(*head, newNode->member.id) != NULL)
    {
        printf("\nMember ID already exists.\n");
        free(newNode);
        return;
    }

    printf("Enter Member Name: ");
    readLine(newNode->member.name, sizeof(newNode->member.name));

    printf("Enter Email: ");
    readLine(newNode->member.email, sizeof(newNode->member.email));

    printf("Enter Phone: ");
    readLine(newNode->member.phone, sizeof(newNode->member.phone));

    mysql_real_escape_string(conn, nameEscaped,
                             newNode->member.name,
                             strlen(newNode->member.name));
    mysql_real_escape_string(conn, emailEscaped,
                             newNode->member.email,
                             strlen(newNode->member.email));
    mysql_real_escape_string(conn, phoneEscaped,
                             newNode->member.phone,
                             strlen(newNode->member.phone));

    snprintf(query, sizeof(query),
             "INSERT INTO members(member_id,member_name,email,phone) "
             "VALUES(%d,'%s','%s','%s')",
             newNode->member.id, nameEscaped,
             emailEscaped, phoneEscaped);

    if (mysql_query(conn, query) != 0)
    {
        printf("\nDatabase insertion failed: %s\n", mysql_error(conn));
        free(newNode);
        return;
    }

    newNode->next = *head;
    *head = newNode;

    printf("\nMember added successfully.\n");
}

void displayMembers(struct MemberNode *head)
{
    struct MemberNode *temp = head;

    if (head == NULL)
    {
        printf("\nNo members available.\n");
        return;
    }

    printf("\n========== MEMBER LIST ==========\n");

    while (temp != NULL)
    {
        printf("\nMember ID : %d\n", temp->member.id);
        printf("Name      : %s\n", temp->member.name);
        printf("Email     : %s\n", temp->member.email);
        printf("Phone     : %s\n", temp->member.phone);
        temp = temp->next;
    }

    printf("\n==================================\n");
}

void deleteMember(struct MemberNode **head, MYSQL *conn)
{
    int id;
    char query[200];
    struct MemberNode *temp = *head;
    struct MemberNode *prev = NULL;

    printf("\nEnter Member ID to delete: ");
    scanf("%d", &id);

    while (temp != NULL && temp->member.id != id)
    {
        prev = temp;
        temp = temp->next;
    }

    if (temp == NULL)
    {
        printf("\nMember not found.\n");
        return;
    }

    snprintf(query, sizeof(query),
             "DELETE FROM members WHERE member_id=%d", id);

    if (mysql_query(conn, query) != 0)
    {
        printf("\nDatabase deletion failed: %s\n", mysql_error(conn));
        return;
    }

    if (prev == NULL)
        *head = temp->next;
    else
        prev->next = temp->next;

    free(temp);
    printf("\nMember deleted successfully.\n");
}

void searchMember(struct MemberNode *head)
{
    int id;
    struct MemberNode *member;

    printf("\nEnter Member ID to search: ");
    scanf("%d", &id);

    member = findMember(head, id);

    if (member == NULL)
    {
        printf("\nMember not found.\n");
        return;
    }

    printf("\n========== MEMBER FOUND ==========\n");
    printf("Member ID : %d\n", member->member.id);
    printf("Name      : %s\n", member->member.name);
    printf("Email     : %s\n", member->member.email);
    printf("Phone     : %s\n", member->member.phone);
    printf("==================================\n");
}

/* ============================================================
   SEARCHING
   ============================================================ */

void linearSearchById(struct Node *head)
{
    int id;
    struct Node *temp;

    printf("\nEnter Book ID: ");
    scanf("%d", &id);

    temp = head;
    while (temp != NULL)
    {
        if (temp->book.id == id)
        {
            printf("\nBook found using Linear Search.\n");
            printBook(&temp->book);
            return;
        }
        temp = temp->next;
    }

    printf("\nBook not found.\n");
}

int copyBooksToArray(struct Node *head, struct Book books[])
{
    int count = 0;
    struct Node *temp = head;

    while (temp != NULL && count < MAX_BOOKS)
    {
        books[count] = temp->book;
        count++;
        temp = temp->next;
    }

    return count;
}

void sortBooksByIdBubble(struct Book books[], int n)
{
    int i, j;
    struct Book temp;

    for (i = 0; i < n - 1; i++)
    {
        int swapped = 0;

        for (j = 0; j < n - i - 1; j++)
        {
            if (books[j].id > books[j + 1].id)
            {
                temp = books[j];
                books[j] = books[j + 1];
                books[j + 1] = temp;
                swapped = 1;
            }
        }

        if (!swapped)
            break;
    }
}

void sortBooksByIdSelection(struct Book books[], int n)
{
    int i, j, minIndex;
    struct Book temp;

    for (i = 0; i < n - 1; i++)
    {
        minIndex = i;

        for (j = i + 1; j < n; j++)
        {
            if (books[j].id < books[minIndex].id)
                minIndex = j;
        }

        if (minIndex != i)
        {
            temp = books[i];
            books[i] = books[minIndex];
            books[minIndex] = temp;
        }
    }
}

void sortBooksByIdInsertion(struct Book books[], int n)
{
    int i, j;
    struct Book key;

    for (i = 1; i < n; i++)
    {
        key = books[i];
        j = i - 1;

        while (j >= 0 && books[j].id > key.id)
        {
            books[j + 1] = books[j];
            j--;
        }

        books[j + 1] = key;
    }
}

void displayBookArray(struct Book books[], int n)
{
    int i;

    if (n == 0)
    {
        printf("\nNo books available.\n");
        return;
    }

    printf("\n========== SORTED BOOKS ==========\n");
    for (i = 0; i < n; i++)
    {
        printf("ID: %d | Title: %s | Author: %s | Category: %s\n",
               books[i].id,
               books[i].title,
               books[i].author,
               books[i].category);
    }
    printf("===================================\n");
}

void sortingMenu(struct Node *head)
{
    struct Book books[MAX_BOOKS];
    int n;
    int choice;

    n = copyBooksToArray(head, books);

    if (n == 0)
    {
        printf("\nNo books available for sorting.\n");
        return;
    }

    printf("\n========== SORTING ==========\n");
    printf("1. Bubble Sort by Book ID\n");
    printf("2. Selection Sort by Book ID\n");
    printf("3. Insertion Sort by Book ID\n");
    printf("4. Back\n");
    printf("Enter your choice: ");
    scanf("%d", &choice);

    switch (choice)
    {
        case 1:
            sortBooksByIdBubble(books, n);
            printf("\nBubble Sort completed.\n");
            displayBookArray(books, n);
            break;

        case 2:
            sortBooksByIdSelection(books, n);
            printf("\nSelection Sort completed.\n");
            displayBookArray(books, n);
            break;

        case 3:
            sortBooksByIdInsertion(books, n);
            printf("\nInsertion Sort completed.\n");
            displayBookArray(books, n);
            break;

        case 4:
            break;

        default:
            printf("\nInvalid choice.\n");
    }
}

void binarySearchById(struct Node *head)
{
    struct Book books[MAX_BOOKS];
    int n;
    int target;
    int low, high, mid;

    n = copyBooksToArray(head, books);

    if (n == 0)
    {
        printf("\nNo books available.\n");
        return;
    }

    /* Binary Search requires sorted data. */
    sortBooksByIdInsertion(books, n);

    printf("\nEnter Book ID for Binary Search: ");
    scanf("%d", &target);

    low = 0;
    high = n - 1;

    while (low <= high)
    {
        mid = low + (high - low) / 2;

        if (books[mid].id == target)
        {
            printf("\nBook found using Binary Search.\n");
            printBook(&books[mid]);
            return;
        }
        else if (books[mid].id < target)
        {
            low = mid + 1;
        }
        else
        {
            high = mid - 1;
        }
    }

    printf("\nBook not found.\n");
}

/* ============================================================
   SMART SEARCH
   ============================================================ */

void smartSearch(struct Node *head)
{
    char keyword[100];
    struct Node *temp = head;
    int found = 0;

    if (head == NULL)
    {
        printf("\nNo books available.\n");
        return;
    }

    clearInputBuffer();
    printf("\nEnter keyword (ID/title/author/category): ");
    readLine(keyword, sizeof(keyword));

    if (strlen(keyword) == 0)
    {
        printf("\nKeyword cannot be empty.\n");
        return;
    }

    printf("\n========== SMART SEARCH RESULTS ==========\n");

    while (temp != NULL)
    {
        char idText[30];

        snprintf(idText, sizeof(idText), "%d", temp->book.id);

        if (containsIgnoreCase(idText, keyword) ||
            containsIgnoreCase(temp->book.title, keyword) ||
            containsIgnoreCase(temp->book.author, keyword) ||
            containsIgnoreCase(temp->book.category, keyword))
        {
            printBook(&temp->book);
            found = 1;
        }

        temp = temp->next;
    }

    if (!found)
        printf("No matching books found.\n");

    printf("===========================================\n");
}

/* ============================================================
   ISSUE / RETURN + ISSUE RECORDS (IN MEMORY)
   ============================================================ */

int nextIssueId(struct IssueRecord *head)
{
    int maxId = 0;
    struct IssueRecord *temp = head;

    while (temp != NULL)
    {
        if (temp->issueId > maxId)
            maxId = temp->issueId;
        temp = temp->next;
    }

    return maxId + 1;
}

struct IssueRecord *findActiveIssue(struct IssueRecord *head, int bookId)
{
    struct IssueRecord *temp = head;

    while (temp != NULL)
    {
        if (temp->bookId == bookId && temp->active == 1)
            return temp;
        temp = temp->next;
    }

    return NULL;
}


void issueBook(struct Node *books,
               struct MemberNode *members,
               struct IssueRecord **issues,
               MYSQL *conn)
{
    int bookId;
    int memberId;
    char date[20];
    char sqlDate[11];
    char query[512];
    struct Node *book;
    struct MemberNode *member;
    struct IssueRecord *record;

    printf("\nEnter Book ID to issue: ");
    if (scanf("%d", &bookId) != 1)
    {
        clearInputBuffer();
        printf("\nInvalid Book ID.\n");
        return;
    }

    book = findBook(books, bookId);
    if (book == NULL)
    {
        printf("\nBook not found.\n");
        return;
    }

    if (!book->book.available)
    {
        printf("\nBook is already issued.\n");
        return;
    }

    printf("Enter Member ID: ");
    if (scanf("%d", &memberId) != 1)
    {
        clearInputBuffer();
        printf("\nInvalid Member ID.\n");
        return;
    }

    member = findMember(members, memberId);
    if (member == NULL)
    {
        printf("\nMember not found. Add the member first.\n");
        return;
    }

    clearInputBuffer();
    printf("Enter Issue Date (DD-MM-YYYY): ");
    readLine(date, sizeof(date));

    /* Validate DD-MM-YYYY and convert to MySQL YYYY-MM-DD. */
    int day, month, year;
    char extra;

    if (sscanf(date, "%2d-%2d-%4d%c",
               &day, &month, &year, &extra) != 3 ||
        day < 1 || day > 31 ||
        month < 1 || month > 12 ||
        year < 1000 || year > 9999)
    {
        printf("\nInvalid date. Use DD-MM-YYYY.\n");
        return;
    }

    snprintf(sqlDate, sizeof(sqlDate), "%04d-%02d-%02d",
             year, month, day);

    record = malloc(sizeof(struct IssueRecord));
    if (record == NULL)
    {
        printf("\nMemory allocation failed.\n");
        return;
    }

    record->memberId = memberId;
    record->bookId = bookId;
    snprintf(record->issueDate, sizeof(record->issueDate), "%s", date);
    record->returnDate[0] = '\0';
    record->active = 1;
    record->next = NULL;

    if (conn == NULL)
    {
        printf("\nMySQL connection is unavailable; issue was not saved.\n");
        free(record);
        return;
    }

    if (mysql_query(conn, "START TRANSACTION") != 0)
    {
        printf("\nCould not start transaction: %s\n", mysql_error(conn));
        free(record);
        return;
    }

    /* Recheck availability in the database to avoid stale local state. */
    snprintf(query, sizeof(query),
             "SELECT availability FROM books WHERE book_id=%d FOR UPDATE",
             bookId);

    if (mysql_query(conn, query) != 0)
    {
        printf("\nCould not check book availability: %s\n", mysql_error(conn));
        mysql_rollback(conn);
        free(record);
        return;
    }

    MYSQL_RES *result = mysql_store_result(conn);
    MYSQL_ROW row = result ? mysql_fetch_row(result) : NULL;

    if (row == NULL || row[0] == NULL || strcmp(row[0], "Available") != 0)
    {
        if (result)
            mysql_free_result(result);

        mysql_rollback(conn);
        free(record);
        book->book.available = 0;
        printf("\nBook is no longer available. Refresh the program and try again.\n");
        return;
    }

    mysql_free_result(result);

    snprintf(query, sizeof(query),
             "INSERT INTO issue_records "
             "(book_id, member_id, issue_date, status) "
             "VALUES (%d, %d, '%s', 'Issued')",
             bookId, memberId, sqlDate);

    if (mysql_query(conn, query) != 0)
    {
        printf("\nCould not save issue record: %s\n", mysql_error(conn));
        mysql_rollback(conn);
        free(record);
        return;
    }

    record->issueId = (int)mysql_insert_id(conn);

    snprintf(query, sizeof(query),
             "UPDATE books SET availability='Issued' WHERE book_id=%d",
             bookId);

    if (mysql_query(conn, query) != 0 || mysql_commit(conn) != 0)
    {
        printf("\nCould not complete issue transaction: %s\n", mysql_error(conn));
        mysql_rollback(conn);
        free(record);
        return;
    }

    record->next = *issues;
    *issues = record;
    book->book.available = 0;

    printf("\nBook issued successfully!\n");
    printf("Issue ID : %d\n", record->issueId);
    printf("Member   : %s\n", member->member.name);
    printf("Book ID  : %d\n", bookId);
}



void returnBook(struct Node *books,
                struct IssueRecord *issues,
                MYSQL *conn)
{
    int bookId;
    int day, month, year;
    char date[20];
    char sqlDate[11];
    char query[512];
    char extra;
    struct Node *book;
    struct IssueRecord *record;
    MYSQL_RES *result;
    MYSQL_ROW row;

    printf("\nEnter Book ID to return: ");
    if (scanf("%d", &bookId) != 1)
    {
        clearInputBuffer();
        printf("\nInvalid Book ID.\n");
        return;
    }

    book = findBook(books, bookId);
    if (book == NULL)
    {
        printf("\nBook not found.\n");
        return;
    }

    if (book->book.available)
    {
        printf("\nBook is already available.\n");
        return;
    }

    record = findActiveIssue(issues, bookId);
    if (record == NULL)
    {
        printf("\nNo active issue record found for this book.\n");
        printf("Return cancelled to protect the issue history.\n");
        return;
    }

    clearInputBuffer();
    printf("Enter Return Date (DD-MM-YYYY): ");
    readLine(date, sizeof(date));

    if (sscanf(date, "%2d-%2d-%4d%c",
               &day, &month, &year, &extra) != 3 ||
        day < 1 || day > 31 ||
        month < 1 || month > 12 ||
        year < 1000 || year > 9999)
    {
        printf("\nInvalid date. Use DD-MM-YYYY.\n");
        return;
    }

    snprintf(sqlDate, sizeof(sqlDate), "%04d-%02d-%02d",
             year, month, day);

    if (conn == NULL)
    {
        printf("\nMySQL connection is unavailable; return was not saved.\n");
        return;
    }

    if (mysql_query(conn, "START TRANSACTION") != 0)
    {
        printf("\nCould not start transaction: %s\n", mysql_error(conn));
        return;
    }

    /* Confirm that this issue record is still active in MySQL. */
    snprintf(query, sizeof(query),
             "SELECT status FROM issue_records "
             "WHERE issue_id=%d AND book_id=%d FOR UPDATE",
             record->issueId, bookId);

    if (mysql_query(conn, query) != 0)
    {
        printf("\nCould not check issue record: %s\n", mysql_error(conn));
        mysql_rollback(conn);
        return;
    }

    result = mysql_store_result(conn);
    row = result ? mysql_fetch_row(result) : NULL;

    if (row == NULL || row[0] == NULL || strcmp(row[0], "Issued") != 0)
    {
        if (result != NULL)
            mysql_free_result(result);

        mysql_rollback(conn);
        printf("\nThis issue record is no longer active in MySQL.\n");
        printf("Refresh the program before trying again.\n");
        return;
    }

    mysql_free_result(result);

    /* Update the issue history with the return date. */
    snprintf(query, sizeof(query),
             "UPDATE issue_records "
             "SET return_date='%s', status='Returned' "
             "WHERE issue_id=%d AND status='Issued'",
             sqlDate, record->issueId);

    if (mysql_query(conn, query) != 0 || mysql_affected_rows(conn) != 1)
    {
        printf("\nCould not update issue history: %s\n", mysql_error(conn));
        mysql_rollback(conn);
        return;
    }

    /* Mark the book available in the same transaction. */
    snprintf(query, sizeof(query),
             "UPDATE books SET availability='Available' "
             "WHERE book_id=%d",
             bookId);

    if (mysql_query(conn, query) != 0 || mysql_commit(conn) != 0)
    {
        printf("\nCould not complete return transaction: %s\n",
               mysql_error(conn));
        mysql_rollback(conn);
        return;
    }

    snprintf(record->returnDate, sizeof(record->returnDate), "%s", date);
    record->active = 0;
    book->book.available = 1;

    printf("\nBook returned successfully!\n");
    printf("Issue ID: %d\n", record->issueId);
    printf("Book ID: %d\n", bookId);
}


void displayIssueRecords(struct IssueRecord *issues,
                         struct MemberNode *members)
{
    struct IssueRecord *temp = issues;

    if (issues == NULL)
    {
        printf("\nNo issue records available.\n");
        return;
    }

    printf("\n========== ISSUE RECORDS ==========\n");

    while (temp != NULL)
    {
        struct MemberNode *member = findMember(members, temp->memberId);

        printf("\nIssue ID    : %d\n", temp->issueId);
        printf("Member ID   : %d\n", temp->memberId);
        printf("Member Name : %s\n",
               member ? member->member.name : "Unknown");
        printf("Book ID     : %d\n", temp->bookId);
        printf("Issue Date  : %s\n", temp->issueDate);
        printf("Return Date : %s\n",
               temp->returnDate[0] ? temp->returnDate : "Not returned");
        printf("Status      : %s\n",
               temp->active ? "Issued" : "Returned");

        temp = temp->next;
    }

    printf("\n===================================\n");
}

/* ============================================================
   RESERVATION QUEUE
   ============================================================ */


void reserveBook(struct ReservationNode **front,
                 struct ReservationNode **rear,
                 struct Node *books,
                 struct MemberNode *members,
                 MYSQL *conn)
{
    struct ReservationNode *newNode;
    struct Node *book;
    struct MemberNode *member;
    int memberId, bookId;
    char query[512];

    printf("\nEnter Member ID: ");
    if (scanf("%d", &memberId) != 1)
    {
        clearInputBuffer();
        printf("\nInvalid Member ID.\n");
        return;
    }

    member = findMember(members, memberId);
    if (member == NULL)
    {
        printf("\nMember not found.\n");
        return;
    }

    printf("Enter Book ID to reserve: ");
    if (scanf("%d", &bookId) != 1)
    {
        clearInputBuffer();
        printf("\nInvalid Book ID.\n");
        return;
    }

    book = findBook(books, bookId);
    if (book == NULL)
    {
        printf("\nBook not found.\n");
        return;
    }

    if (book->book.available)
    {
        printf("\nBook is currently available. Issue it directly.\n");
        return;
    }

    if (conn == NULL)
    {
        printf("\nMySQL connection is unavailable; reservation was not saved.\n");
        return;
    }

    /* Save the reservation to MySQL first. */
    snprintf(query, sizeof(query),
             "INSERT INTO reservations "
             "(member_id, book_id, reservation_date, status) "
             "VALUES (%d, %d, CURDATE(), 'Waiting')",
             memberId, bookId);

    if (mysql_query(conn, query) != 0)
    {
        printf("\nCould not save reservation: %s\n", mysql_error(conn));
        return;
    }

    newNode = malloc(sizeof(struct ReservationNode));
    if (newNode == NULL)
    {
        printf("\nReservation saved in MySQL, but queue memory allocation failed.\n");
        printf("The saved reservation remains in the database.\n");
        return;
    }

    newNode->reservation.memberId = memberId;
    newNode->reservation.bookId = bookId;

    snprintf(newNode->reservation.memberName,
             sizeof(newNode->reservation.memberName),
             "%s", member->member.name);

    newNode->next = NULL;

    if (*front == NULL)
    {
        *front = newNode;
        *rear = newNode;
    }
    else
    {
        (*rear)->next = newNode;
        *rear = newNode;
    }

    printf("\nReservation added successfully!\n");
    printf("Member: %s\n", member->member.name);
    printf("Book ID: %d\n", bookId);
    printf("Status: Waiting\n");
}



void displayReservations(MYSQL *conn)
{
    MYSQL_RES *result;
    MYSQL_ROW row;

    if (conn == NULL)
    {
        printf("\nMySQL connection is unavailable.\n");
        return;
    }

    const char *query =
        "SELECT r.reservation_id, r.member_id, m.member_name, "
        "r.book_id, b.title, "
        "DATE_FORMAT(r.reservation_date, '%d-%m-%Y'), r.status "
        "FROM reservations r "
        "LEFT JOIN members m ON r.member_id = m.member_id "
        "LEFT JOIN books b ON r.book_id = b.book_id "
        "ORDER BY r.reservation_id ASC";

    if (mysql_query(conn, query) != 0)
    {
        printf("\nCould not load reservations: %s\n", mysql_error(conn));
        return;
    }

    result = mysql_store_result(conn);
    if (result == NULL)
    {
        printf("\nCould not retrieve reservations: %s\n", mysql_error(conn));
        return;
    }

    if (mysql_num_rows(result) == 0)
    {
        printf("\nNo reservations found in the database.\n");
        mysql_free_result(result);
        return;
    }

    printf("\n================ SAVED RESERVATIONS ================\n");

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        printf("\nReservation ID : %s\n", row[0] ? row[0] : "N/A");
        printf("Member ID      : %s\n", row[1] ? row[1] : "N/A");
        printf("Member Name    : %s\n", row[2] ? row[2] : "Unknown");
        printf("Book ID        : %s\n", row[3] ? row[3] : "N/A");
        printf("Book Title     : %s\n", row[4] ? row[4] : "Unknown");
        printf("Date           : %s\n", row[5] ? row[5] : "N/A");
        printf("Status         : %s\n", row[6] ? row[6] : "Unknown");
        printf("----------------------------------------------------\n");
    }

    printf("\n====================================================\n");

    mysql_free_result(result);
}



void processNextReservation(struct ReservationNode **front,
                            struct ReservationNode **rear,
                            struct Node *books,
                            MYSQL *conn,
                            struct IssueRecord **issues)
{
    MYSQL_RES *result = NULL;
    MYSQL_ROW row;
    struct ReservationNode *current, *previous;
    struct Node *book;
    struct IssueRecord *record;
    int reservationId, memberId, bookId;
    char date[20], sqlDate[11], query[512];
    int day, month, year;
    char extra;

    if (conn == NULL)
    {
        printf("\nMySQL connection is unavailable.\n");
        return;
    }

    if (mysql_query(conn, "START TRANSACTION") != 0)
    {
        printf("\nCould not start transaction: %s\n", mysql_error(conn));
        return;
    }

    if (mysql_query(conn,
        "SELECT reservation_id, member_id, book_id "
        "FROM reservations WHERE status='Waiting' "
        "ORDER BY reservation_id ASC LIMIT 1 FOR UPDATE") != 0)
    {
        printf("\nCould not load reservation: %s\n", mysql_error(conn));
        mysql_rollback(conn);
        return;
    }

    result = mysql_store_result(conn);
    row = result ? mysql_fetch_row(result) : NULL;

    if (row == NULL)
    {
        if (result)
            mysql_free_result(result);
        mysql_rollback(conn);
        printf("\nNo reservations in the waiting queue.\n");
        return;
    }

    reservationId = atoi(row[0]);
    memberId = atoi(row[1]);
    bookId = atoi(row[2]);
    mysql_free_result(result);
    result = NULL;

    book = findBook(books, bookId);

    snprintf(query, sizeof(query),
             "SELECT availability FROM books WHERE book_id=%d FOR UPDATE",
             bookId);

    if (mysql_query(conn, query) != 0)
    {
        printf("\nCould not check book availability: %s\n", mysql_error(conn));
        mysql_rollback(conn);
        return;
    }

    result = mysql_store_result(conn);
    row = result ? mysql_fetch_row(result) : NULL;

    if (row == NULL || row[0] == NULL || strcmp(row[0], "Available") != 0)
    {
        if (result)
            mysql_free_result(result);
        mysql_rollback(conn);

        if (book)
            book->book.available = 0;

        printf("\nThe oldest reservation's book is still issued.\n");
        printf("Reservation %d remains Waiting.\n", reservationId);
        return;
    }

    mysql_free_result(result);
    result = NULL;

    printf("Enter Issue Date (DD-MM-YYYY): ");
    clearInputBuffer();
    readLine(date, sizeof(date));

    if (sscanf(date, "%2d-%2d-%4d%c",
               &day, &month, &year, &extra) != 3 ||
        day < 1 || day > 31 ||
        month < 1 || month > 12 ||
        year < 1000 || year > 9999)
    {
        mysql_rollback(conn);
        printf("\nInvalid date. No records were changed.\n");
        return;
    }

    snprintf(sqlDate, sizeof(sqlDate), "%04d-%02d-%02d",
             year, month, day);

    record = malloc(sizeof(struct IssueRecord));
    if (record == NULL)
    {
        mysql_rollback(conn);
        printf("\nMemory allocation failed.\n");
        return;
    }

    record->memberId = memberId;
    record->bookId = bookId;
    snprintf(record->issueDate, sizeof(record->issueDate), "%s", date);
    record->returnDate[0] = '\0';
    record->active = 1;
    record->next = NULL;

    snprintf(query, sizeof(query),
             "INSERT INTO issue_records "
             "(book_id, member_id, issue_date, status) "
             "VALUES (%d, %d, '%s', 'Issued')",
             bookId, memberId, sqlDate);

    if (mysql_query(conn, query) != 0)
    {
        printf("\nCould not save issue record: %s\n", mysql_error(conn));
        mysql_rollback(conn);
        free(record);
        return;
    }

    record->issueId = (int)mysql_insert_id(conn);

    snprintf(query, sizeof(query),
             "UPDATE books SET availability='Issued' WHERE book_id=%d",
             bookId);

    if (mysql_query(conn, query) != 0)
    {
        printf("\nCould not update book: %s\n", mysql_error(conn));
        mysql_rollback(conn);
        free(record);
        return;
    }

    snprintf(query, sizeof(query),
             "UPDATE reservations SET status='Fulfilled' "
             "WHERE reservation_id=%d AND status='Waiting'",
             reservationId);

    if (mysql_query(conn, query) != 0 || mysql_affected_rows(conn) != 1)
    {
        printf("\nCould not update reservation: %s\n", mysql_error(conn));
        mysql_rollback(conn);
        free(record);
        return;
    }

    if (mysql_commit(conn) != 0)
    {
        printf("\nTransaction commit failed: %s\n", mysql_error(conn));
        mysql_rollback(conn);
        free(record);
        return;
    }

    record->next = *issues;
    *issues = record;

    if (book)
        book->book.available = 0;

    /* Remove the matching reservation from the in-memory queue, if present. */
    previous = NULL;
    current = *front;

    while (current != NULL)
    {
        if (current->reservation.memberId == memberId &&
            current->reservation.bookId == bookId)
        {
            if (previous == NULL)
                *front = current->next;
            else
                previous->next = current->next;

            if (*rear == current)
                *rear = previous;

            free(current);
            break;
        }

        previous = current;
        current = current->next;
    }

    printf("\nReservation processed successfully!\n");
    printf("Reservation ID : %d\n", reservationId);
    printf("Member ID      : %d\n", memberId);
    printf("Book ID        : %d\n", bookId);
    printf("Issue ID       : %d\n", record->issueId);
    printf("Reservation status: Fulfilled\n");
}

/* ============================================================
   STACK
   ============================================================ */

void push(struct StackNode **top, int value)
{
    struct StackNode *newNode = malloc(sizeof(struct StackNode));

    if (newNode == NULL)
    {
        printf("Memory allocation failed.\n");
        return;
    }

    newNode->data = value;
    newNode->next = *top;
    *top = newNode;

    printf("%d pushed into stack.\n", value);
}

void pop(struct StackNode **top)
{
    struct StackNode *temp;

    if (*top == NULL)
    {
        printf("Stack is empty.\n");
        return;
    }

    temp = *top;
    printf("%d popped from stack.\n", temp->data);
    *top = temp->next;
    free(temp);
}

void peek(struct StackNode *top)
{
    if (top == NULL)
    {
        printf("Stack is empty.\n");
        return;
    }

    printf("Top element: %d\n", top->data);
}

void displayStack(struct StackNode *top)
{
    if (top == NULL)
    {
        printf("\nStack is empty.\n");
        return;
    }

    printf("\n========== STACK ==========\n");
    while (top != NULL)
    {
        printf("%d\n", top->data);
        top = top->next;
    }
    printf("===========================\n");
}

/* ============================================================
   QUEUE
   ============================================================ */

void enqueue(struct QueueNode **front,
             struct QueueNode **rear,
             int value)
{
    struct QueueNode *newNode = malloc(sizeof(struct QueueNode));

    if (newNode == NULL)
    {
        printf("Memory allocation failed.\n");
        return;
    }

    newNode->data = value;
    newNode->next = NULL;

    if (*front == NULL)
    {
        *front = newNode;
        *rear = newNode;
    }
    else
    {
        (*rear)->next = newNode;
        *rear = newNode;
    }

    printf("%d added to queue.\n", value);
}

void dequeue(struct QueueNode **front,
             struct QueueNode **rear)
{
    struct QueueNode *temp;

    if (*front == NULL)
    {
        printf("Queue is empty.\n");
        return;
    }

    temp = *front;
    printf("%d removed from queue.\n", temp->data);
    *front = temp->next;

    if (*front == NULL)
        *rear = NULL;

    free(temp);
}

void showQueueFront(struct QueueNode *front)
{
    if (front == NULL)
    {
        printf("Queue is empty.\n");
        return;
    }

    printf("Front element: %d\n", front->data);
}

void displayQueue(struct QueueNode *front)
{
    if (front == NULL)
    {
        printf("\nQueue is empty.\n");
        return;
    }

    printf("\n========== QUEUE ==========\n");
    while (front != NULL)
    {
        printf("%d\n", front->data);
        front = front->next;
    }
    printf("===========================\n");
}

/* ============================================================
   BINARY SEARCH TREE
   ============================================================ */

struct TreeNode *createTreeNode(struct Book book)
{
    struct TreeNode *newNode = malloc(sizeof(struct TreeNode));

    if (newNode == NULL)
        return NULL;

    newNode->book = book;
    newNode->left = NULL;
    newNode->right = NULL;

    return newNode;
}

struct TreeNode *insertBST(struct TreeNode *root, struct Book book)
{
    if (root == NULL)
        return createTreeNode(book);

    if (book.id < root->book.id)
        root->left = insertBST(root->left, book);
    else if (book.id > root->book.id)
        root->right = insertBST(root->right, book);

    return root;
}

struct TreeNode *buildBST(struct Node *head)
{
    struct TreeNode *root = NULL;
    struct Node *temp = head;

    while (temp != NULL)
    {
        root = insertBST(root, temp->book);
        temp = temp->next;
    }

    return root;
}

struct TreeNode *searchBST(struct TreeNode *root, int id)
{
    if (root == NULL || root->book.id == id)
        return root;

    if (id < root->book.id)
        return searchBST(root->left, id);

    return searchBST(root->right, id);
}

void inorderBST(struct TreeNode *root)
{
    if (root == NULL)
        return;

    inorderBST(root->left);
    printf("%d - %s\n", root->book.id, root->book.title);
    inorderBST(root->right);
}

void preorderBST(struct TreeNode *root)
{
    if (root == NULL)
        return;

    printf("%d - %s\n", root->book.id, root->book.title);
    preorderBST(root->left);
    preorderBST(root->right);
}

void postorderBST(struct TreeNode *root)
{
    if (root == NULL)
        return;

    postorderBST(root->left);
    postorderBST(root->right);
    printf("%d - %s\n", root->book.id, root->book.title);
}

void freeBST(struct TreeNode *root)
{
    if (root == NULL)
        return;

    freeBST(root->left);
    freeBST(root->right);
    free(root);
}

void bstMenu(struct Node *books)
{
    struct TreeNode *root;
    struct TreeNode *found;
    int choice;
    int id;

    if (books == NULL)
    {
        printf("\nNo books available to build BST.\n");
        return;
    }

    root = buildBST(books);

    while (1)
    {
        printf("\n========== BINARY SEARCH TREE ==========\n");
        printf("1. Search Book ID\n");
        printf("2. Inorder Traversal\n");
        printf("3. Preorder Traversal\n");
        printf("4. Postorder Traversal\n");
        printf("5. Back\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);

        switch (choice)
        {
            case 1:
                printf("Enter Book ID: ");
                scanf("%d", &id);

                found = searchBST(root, id);
                if (found != NULL)
                {
                    printf("\nBook found in BST.\n");
                    printBook(&found->book);
                }
                else
                {
                    printf("\nBook not found in BST.\n");
                }
                break;

            case 2:
                printf("\nInorder Traversal:\n");
                inorderBST(root);
                break;

            case 3:
                printf("\nPreorder Traversal:\n");
                preorderBST(root);
                break;

            case 4:
                printf("\nPostorder Traversal:\n");
                postorderBST(root);
                break;

            case 5:
                freeBST(root);
                return;

            default:
                printf("\nInvalid choice.\n");
        }
    }
}

/* ============================================================
   GRAPH + BFS + DFS

   Graph model:
   Each book is a vertex. Two books are connected when they
   belong to the same category. This gives a simple library
   recommendation/relationship graph.
   ============================================================ */

int buildBookGraph(struct Node *head,
                   struct Book books[],
                   int graph[MAX_GRAPH][MAX_GRAPH])
{
    int n = copyBooksToArray(head, books);
    int i, j;

    for (i = 0; i < MAX_GRAPH; i++)
        for (j = 0; j < MAX_GRAPH; j++)
            graph[i][j] = 0;

    for (i = 0; i < n; i++)
    {
        for (j = i + 1; j < n; j++)
        {
            if (containsIgnoreCase(books[i].category,
                                   books[j].category) &&
                containsIgnoreCase(books[j].category,
                                   books[i].category))
            {
                graph[i][j] = 1;
                graph[j][i] = 1;
            }
        }
    }

    return n;
}

int findBookIndexInArray(struct Book books[], int n, int bookId)
{
    int i;

    for (i = 0; i < n; i++)
    {
        if (books[i].id == bookId)
            return i;
    }

    return -1;
}

void bfs(struct Book books[], int n,
         int graph[MAX_GRAPH][MAX_GRAPH], int start)
{
    int visited[MAX_GRAPH] = {0};
    int queue[MAX_GRAPH];
    int front = 0;
    int rear = 0;
    int i;

    visited[start] = 1;
    queue[rear++] = start;

    printf("\nBFS Traversal:\n");

    while (front < rear)
    {
        int current = queue[front++];

        printf("%d - %s\n",
               books[current].id,
               books[current].title);

        for (i = 0; i < n; i++)
        {
            if (graph[current][i] && !visited[i])
            {
                visited[i] = 1;
                queue[rear++] = i;
            }
        }
    }
}

void dfsUtil(struct Book books[], int n,
             int graph[MAX_GRAPH][MAX_GRAPH],
             int current, int visited[])
{
    int i;

    visited[current] = 1;

    printf("%d - %s\n",
           books[current].id,
           books[current].title);

    for (i = 0; i < n; i++)
    {
        if (graph[current][i] && !visited[i])
            dfsUtil(books, n, graph, i, visited);
    }
}

void dfs(struct Book books[], int n,
         int graph[MAX_GRAPH][MAX_GRAPH], int start)
{
    int visited[MAX_GRAPH] = {0};

    printf("\nDFS Traversal:\n");
    dfsUtil(books, n, graph, start, visited);
}

void graphMenu(struct Node *head)
{
    struct Book books[MAX_GRAPH];
    int graph[MAX_GRAPH][MAX_GRAPH];
    int n;
    int startId;
    int startIndex;
    int choice;

    n = buildBookGraph(head, books, graph);

    if (n == 0)
    {
        printf("\nNo books available to build graph.\n");
        return;
    }

    printf("\n========== LIBRARY GRAPH ==========\n");
    printf("Books are vertices. Books in the same category are connected.\n");

    while (1)
    {
        printf("\n1. BFS\n");
        printf("2. DFS\n");
        printf("3. Display Adjacency Matrix\n");
        printf("4. Back\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);

        switch (choice)
        {
            case 1:
            case 2:
                printf("Enter starting Book ID: ");
                scanf("%d", &startId);

                startIndex = findBookIndexInArray(books, n, startId);

                if (startIndex == -1)
                {
                    printf("\nBook ID not found.\n");
                    break;
                }

                if (choice == 1)
                    bfs(books, n, graph, startIndex);
                else
                    dfs(books, n, graph, startIndex);
                break;

            case 3:
            {
                int i, j;

                printf("\nAdjacency Matrix:\n    ");
                for (i = 0; i < n; i++)
                    printf("%4d", books[i].id);

                printf("\n");

                for (i = 0; i < n; i++)
                {
                    printf("%4d", books[i].id);
                    for (j = 0; j < n; j++)
                        printf("%4d", graph[i][j]);
                    printf("\n");
                }
                break;
            }

            case 4:
                return;

            default:
                printf("\nInvalid choice.\n");
        }
    }
}


/* ============================================================
   PHASE 4: GREEDY BOOK PURCHASE PLANNER

   Greedy rule: choose books in descending order of estimated
   priority-per-rupee (priority score / purchase cost), while
   never exceeding the entered budget. Each book is indivisible.
   This is a practical greedy heuristic, not a guarantee of the
   globally optimal combination for every budget.
   ============================================================ */

void greedyPurchasePlanner(struct Node *head, MYSQL *conn)
{
    struct PurchaseOption {
        int id;
        char title[MAX_TITLE];
        double cost;
        int borrowingCount;
        double priority;
        double ratio;
        int selected;
    } options[MAX_BOOKS], temp;

    MYSQL_RES *result;
    MYSQL_ROW row;
    int count = 0, i, j;
    double budget, remaining, totalCost = 0.0;
    char query[512];

    if (head == NULL) {
        printf("\nNo books available for purchase planning.\n");
        return;
    }
    if (conn == NULL) {
        printf("\nDatabase connection is unavailable.\n");
        return;
    }

    printf("\n========== GREEDY BOOK PURCHASE PLANNER ==========\n");
    printf("Enter the available purchase budget (rupees): ");
    if (scanf("%lf", &budget) != 1 || budget <= 0.0) {
        clearInputBuffer();
        printf("\nInvalid budget. Enter a positive number.\n");
        return;
    }

    snprintf(query, sizeof(query),
        "SELECT b.book_id, b.title, b.purchase_price, COUNT(i.issue_id) "
        "FROM books b LEFT JOIN issue_records i ON i.book_id = b.book_id "
        "AND i.issue_date >= DATE_SUB(CURDATE(), INTERVAL 6 MONTH) "
        "AND i.issue_date <= CURDATE() "
        "GROUP BY b.book_id, b.title, b.purchase_price ORDER BY b.book_id");

    if (mysql_query(conn, query) != 0) {
        printf("\nCould not load planner data: %s\n", mysql_error(conn));
        return;
    }
    result = mysql_store_result(conn);
    if (result == NULL) {
        printf("\nCould not retrieve planner data: %s\n", mysql_error(conn));
        return;
    }

    while ((row = mysql_fetch_row(result)) != NULL && count < MAX_BOOKS) {
        double cost = row[2] ? atof(row[2]) : 0.0;
        if (cost <= 0.0) {
            printf("Skipping Book ID %s (%s): purchase price is not set.\n",
                   row[0] ? row[0] : "?", row[1] ? row[1] : "Unknown");
            continue;
        }
        options[count].id = atoi(row[0]);
        snprintf(options[count].title, sizeof(options[count].title), "%s",
                 row[1] ? row[1] : "");
        options[count].cost = cost;
        options[count].borrowingCount = row[3] ? atoi(row[3]) : 0;
        options[count].priority = options[count].borrowingCount + 1.0;
        options[count].ratio = options[count].priority / cost;
        options[count].selected = 0;
        count++;
    }
    mysql_free_result(result);

    if (count == 0) {
        printf("\nNo books have a valid purchase price. Update prices in the catalog first.\n");
        return;
    }

    for (i = 0; i < count - 1; i++) {
        for (j = 0; j < count - i - 1; j++) {
            if (options[j].ratio < options[j + 1].ratio) {
                temp = options[j];
                options[j] = options[j + 1];
                options[j + 1] = temp;
            }
        }
    }

    remaining = budget;
    printf("\nPriority = borrowing count in the last six months + 1.\n");
    for (i = 0; i < count; i++) {
        if (options[i].cost <= remaining) {
            options[i].selected = 1;
            remaining -= options[i].cost;
            totalCost += options[i].cost;
            printf("SELECTED | ID: %d | %-30s | Price: Rs. %.2f | Borrowed: %d | Priority: %.0f | Ratio: %.4f\n",
                   options[i].id, options[i].title, options[i].cost,
                   options[i].borrowingCount, options[i].priority, options[i].ratio);
        } else {
            printf("SKIPPED  | ID: %d | %-30s | Price: Rs. %.2f | Borrowed: %d | Priority: %.0f | Remaining: Rs. %.2f\n",
                   options[i].id, options[i].title, options[i].cost,
                   options[i].borrowingCount, options[i].priority, remaining);
        }
    }

    printf("\n========== PURCHASE PLAN SUMMARY ==========\n");
    printf("Initial budget : Rs. %.2f\n", budget);
    printf("Total cost     : Rs. %.2f\n", totalCost);
    printf("Budget left    : Rs. %.2f\n", remaining);
    {
        int selectedCount = 0;
        for (i = 0; i < count; i++)
            if (options[i].selected) selectedCount++;
        printf("Books selected : %d of %d\n", selectedCount, count);
    }
    printf("Note: Greedy is a heuristic and may not find the globally optimal combination.\n");
    printf("No database records or actual stock levels were changed.\n");
    printf("============================================\n");
}

/* ============================================================
   CLEANUP
   ============================================================ */

void freeBookList(struct Node *head)
{
    struct Node *temp;

    while (head != NULL)
    {
        temp = head;
        head = head->next;
        free(temp);
    }
}

void freeMemberList(struct MemberNode *head)
{
    struct MemberNode *temp;

    while (head != NULL)
    {
        temp = head;
        head = head->next;
        free(temp);
    }
}

void freeStack(struct StackNode *top)
{
    struct StackNode *temp;

    while (top != NULL)
    {
        temp = top;
        top = top->next;
        free(temp);
    }
}

void freeQueue(struct QueueNode *front)
{
    struct QueueNode *temp;

    while (front != NULL)
    {
        temp = front;
        front = front->next;
        free(temp);
    }
}

void freeReservations(struct ReservationNode *front)
{
    struct ReservationNode *temp;

    while (front != NULL)
    {
        temp = front;
        front = front->next;
        free(temp);
    }
}

void freeIssueRecords(struct IssueRecord *head)
{
    struct IssueRecord *temp;

    while (head != NULL)
    {
        temp = head;
        head = head->next;
        free(temp);
    }
}

/* ============================================================
   MAIN
   ============================================================ */

int main(void)
{
    struct Node *bookHead = NULL;
    struct MemberNode *memberHead = NULL;
    struct StackNode *stackTop = NULL;
    struct QueueNode *queueFront = NULL;
    struct QueueNode *queueRear = NULL;
    struct ReservationNode *reservationFront = NULL;
    struct ReservationNode *reservationRear = NULL;
    struct IssueRecord *issueHead = NULL;

    MYSQL *conn;
    int choice;

    conn = mysql_init(NULL);

    if (conn == NULL)
    {
        printf("MySQL initialization failed!\n");
        return 1;
    }

    /* Read credentials from environment variables when available,
       fall back to compile-time defaults for offline / standalone use. */
    const char *db_user = getenv("LIBRARY_DB_USER");
    const char *db_pass = getenv("LIBRARY_DB_PASSWORD");
    if (db_user == NULL) db_user = "library_user";
    if (db_pass == NULL) db_pass = "";

    if (mysql_real_connect(conn,
                           "localhost",
                           db_user,
                           db_pass,
                           "library_db",
                           0, NULL, 0) == NULL)
    {
        printf("MySQL connection failed!\n");
        printf("Error: %s\n", mysql_error(conn));
        mysql_close(conn);
        return 1;
    }

    printf("\nMySQL Database Connected Successfully!\n");

    loadBooksFromDatabase(&bookHead, conn);
    loadMembersFromDatabase(&memberHead, conn);
    loadIssuesFromDatabase(&issueHead, conn);

    printSeparator();
    printf("   LIBRARY MANAGEMENT & SMART SEARCH SYSTEM\n");
    printSeparator();

    while (1)
    {
        printf("\n============== MAIN MENU ==============\n");
        printf(" 1. Add Book\n");
        printf(" 2. Delete Book\n");
        printf(" 3. Display Books\n");
        printf(" 4. Linear Search Book\n");
        printf(" 5. Binary Search Book\n");
        printf(" 6. Sorting\n");
        printf(" 7. Smart Search\n");
        printf(" 8. Issue Book\n");
        printf(" 9. Return Book\n");
        printf("10. Add Member\n");
        printf("11. Delete Member\n");
        printf("12. Display Members\n");
        printf("13. Search Member\n");
        printf("14. Reserve Book\n");
        printf("15. Display Reservations\n");
        printf("16. Process Next Reservation\n");
        printf("17. Display Issue Records\n");
        printf("18. Stack Operations\n");
        printf("19. Queue Operations\n");
        printf("20. Binary Search Tree\n");
        printf("21. Graph / BFS / DFS\n");
        printf("22. Greedy Book Purchase Planner\n");
        printf("23. Exit\n");
        printf("========================================\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);

        switch (choice)
        {
            case 1:
                insertBook(&bookHead, conn);
                break;

            case 2:
                deleteBook(&bookHead, conn);
                break;

            case 3:
                displayBooks(bookHead);
                break;

            case 4:
                linearSearchById(bookHead);
                break;

            case 5:
                binarySearchById(bookHead);
                break;

            case 6:
                sortingMenu(bookHead);
                break;

            case 7:
                smartSearch(bookHead);
                break;

            case 8:
                issueBook(bookHead, memberHead, &issueHead, conn);
                break;

            case 9:
                returnBook(bookHead, issueHead, conn);
                break;

            case 10:
                addMember(&memberHead, conn);
                break;

            case 11:
                deleteMember(&memberHead, conn);
                break;

            case 12:
                displayMembers(memberHead);
                break;

            case 13:
                searchMember(memberHead);
                break;

           case 14:
    reserveBook(&reservationFront,
                &reservationRear,
                bookHead,
                memberHead,
                conn);
    break;

           case 15:
    displayReservations(conn);
    break;
            case 16:
                processNextReservation(&reservationFront,
                                       &reservationRear,
                                       bookHead,
                                       conn,
                                       &issueHead);
                break;

            case 17:
                displayIssueRecords(issueHead, memberHead);
                break;

            case 18:
            {
                int subChoice, value;

                while (1)
                {
                    printf("\n========== STACK OPERATIONS ==========\n");
                    printf("1. Push\n");
                    printf("2. Pop\n");
                    printf("3. Peek\n");
                    printf("4. Display Stack\n");
                    printf("5. Back\n");
                    printf("Enter your choice: ");
                    scanf("%d", &subChoice);

                    switch (subChoice)
                    {
                        case 1:
                            printf("Enter value: ");
                            scanf("%d", &value);
                            push(&stackTop, value);
                            break;
                        case 2:
                            pop(&stackTop);
                            break;
                        case 3:
                            peek(stackTop);
                            break;
                        case 4:
                            displayStack(stackTop);
                            break;
                        case 5:
                            goto stack_done;
                        default:
                            printf("Invalid choice.\n");
                    }
                }

            stack_done:
                break;
            }

            case 19:
            {
                int subChoice, value;

                while (1)
                {
                    printf("\n========== QUEUE OPERATIONS ==========\n");
                    printf("1. Enqueue\n");
                    printf("2. Dequeue\n");
                    printf("3. Front\n");
                    printf("4. Display Queue\n");
                    printf("5. Back\n");
                    printf("Enter your choice: ");
                    scanf("%d", &subChoice);

                    switch (subChoice)
                    {
                        case 1:
                            printf("Enter value: ");
                            scanf("%d", &value);
                            enqueue(&queueFront, &queueRear, value);
                            break;
                        case 2:
                            dequeue(&queueFront, &queueRear);
                            break;
                        case 3:
                            showQueueFront(queueFront);
                            break;
                        case 4:
                            displayQueue(queueFront);
                            break;
                        case 5:
                            goto queue_done;
                        default:
                            printf("Invalid choice.\n");
                    }
                }

            queue_done:
                break;
            }

            case 20:
                bstMenu(bookHead);
                break;

            case 21:
                graphMenu(bookHead);
                break;

            case 22:
                greedyPurchasePlanner(bookHead, conn);
                break;

            case 23:
                printf("\nThank you for using the Library Management System!\n");

                freeBookList(bookHead);
                freeMemberList(memberHead);
                freeStack(stackTop);
                freeQueue(queueFront);
                freeReservations(reservationFront);
                freeIssueRecords(issueHead);
                mysql_close(conn);

                return 0;

            default:
                printf("\nInvalid choice! Please try again.\n");
        }
    }

    return 0;
}
