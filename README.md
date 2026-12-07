# Library Management System — DSA Project

A complete, working Library Management System built with **C / DSA**, **Python Flask**, **Vanilla JavaScript**, and **MySQL**.

---

## Features

| Module | Features |
|---|---|
| **Book Catalog** | List, Add, Edit, Delete, Smart Search (ID/title/author/category) |
| **Members** | List, Register, Edit, Delete, Smart Search |
| **Issue / Return** | Issue books to members, return books, availability tracking |
| **Issue History** | Full transaction log with status (Issued / Returned) |
| **Reservation Queue** | FIFO reservation queue per book, cancel reservations |
| **Login** | Demo authentication (admin / admin123) |
| **C DSA Program** | Interactive terminal with Linked List, BST, BFS/DFS Graph, Stack, Queue, Sorting, Searching |

---

## Technology Stack

| Layer | Technology |
|---|---|
| Frontend | HTML5, CSS3, Vanilla JavaScript, Fetch API |
| Backend | Python 3, Flask |
| Database | MySQL 8, `library_db` |
| DSA Component | C, MySQL C API |

---

## Project Structure

```
Libray mangement system DSA/
├── api.py                  ← Flask REST API (all endpoints)
├── main.c                  ← C DSA program (linked lists, BST, graph, etc.)
├── mysql_test.c            ← MySQL connection test in C
├── start.sh                ← Quick-start script
├── front end/
│   ├── index.html          ← Dashboard (5 tabs)
│   ├── app.js              ← All frontend logic, API integration
│   ├── styles.css          ← Dashboard styles
│   ├── login.html          ← Login page
│   ├── login.js            ← Login logic
│   └── login.css           ← Login styles
└── .venv/                  ← Python virtual environment
```

---

## Prerequisites

- Python 3.10+
- MySQL 8
- `libmysqlclient-dev` (for compiling `main.c`)
- GCC

---

## MySQL Setup

```sql
-- Create database and user (run as MySQL root)
CREATE DATABASE IF NOT EXISTS library_db CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci;
CREATE USER IF NOT EXISTS 'library_user'@'localhost' IDENTIFIED BY 'REPLACE_WITH_YOUR_OWN_PASSWORD';
GRANT ALL PRIVILEGES ON library_db.* TO 'library_user'@'localhost';
FLUSH PRIVILEGES;

USE library_db;

CREATE TABLE IF NOT EXISTS books (
  book_id      INT          NOT NULL,
  title        VARCHAR(100) NOT NULL,
  author       VARCHAR(100) NOT NULL,
  category     VARCHAR(50)  DEFAULT NULL,
  availability VARCHAR(20)  DEFAULT 'Available',
  PRIMARY KEY (book_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS members (
  member_id   INT          NOT NULL,
  member_name VARCHAR(100) NOT NULL,
  email       VARCHAR(100) DEFAULT NULL,
  phone       VARCHAR(20)  DEFAULT NULL,
  PRIMARY KEY (member_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS issue_records (
  issue_id    INT         NOT NULL AUTO_INCREMENT,
  book_id     INT         NOT NULL,
  member_id   INT         NOT NULL,
  issue_date  DATE        NOT NULL,
  return_date DATE        DEFAULT NULL,
  status      VARCHAR(20) DEFAULT 'Issued',
  PRIMARY KEY (issue_id),
  FOREIGN KEY (book_id)   REFERENCES books(book_id),
  FOREIGN KEY (member_id) REFERENCES members(member_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS reservations (
  reservation_id   INT         NOT NULL AUTO_INCREMENT,
  member_id        INT         NOT NULL,
  book_id          INT         NOT NULL,
  reservation_date DATE        NOT NULL,
  status           VARCHAR(20) DEFAULT 'Waiting',
  PRIMARY KEY (reservation_id),
  FOREIGN KEY (member_id) REFERENCES members(member_id),
  FOREIGN KEY (book_id)   REFERENCES books(book_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
```

---

## Environment Variables

The Flask API reads credentials from environment variables:

| Variable | Description |
|---|---|
| `LIBRARY_DB_USER` | MySQL username (default: `library_user`) |
| `LIBRARY_DB_PASSWORD` | MySQL password |

Set them before starting Flask:

```bash
export LIBRARY_DB_USER=library_user
read -rsp "MySQL password: " LIBRARY_DB_PASSWORD; echo
export LIBRARY_DB_PASSWORD
```

Never store database passwords in source files.

---

## Running the Application

### Method 1 — Quick start script (recommended)

```bash
cd "Libray mangement system DSA"
bash start.sh
```

### Method 2 — Manual

```bash
cd "Libray mangement system DSA"
export LIBRARY_DB_USER=library_user
read -rsp "MySQL password: " LIBRARY_DB_PASSWORD; echo
export LIBRARY_DB_PASSWORD
.venv/bin/flask --app api run --host=127.0.0.1 --port=5000
```

Then open **http://127.0.0.1:5000** in your browser.

**Demo login:** `admin` / `admin123`

---

## Running the C DSA Program

```bash
cd "Libray mangement system DSA"

# Build (if not already built)
gcc main.c -o library_dsa $(mysql_config --cflags --libs)

# Run
read -rsp "MySQL password: " LIBRARY_DB_PASSWORD; echo
export LIBRARY_DB_USER=library_user LIBRARY_DB_PASSWORD
./library_dsa
unset LIBRARY_DB_PASSWORD
```

The C program connects to MySQL and provides an interactive terminal menu.

---

## API Endpoints

### Books
| Method | Endpoint | Description |
|---|---|---|
| GET | `/api/books` | List all books |
| GET | `/api/books/<id>` | Get a single book |
| POST | `/api/books` | Add a book |
| PUT | `/api/books/<id>` | Update a book |
| DELETE | `/api/books/<id>` | Delete a book (blocked if actively issued) |

### Members
| Method | Endpoint | Description |
|---|---|---|
| GET | `/api/members` | List all members |
| GET | `/api/members/<id>` | Get a single member |
| POST | `/api/members` | Register a member |
| PUT | `/api/members/<id>` | Update a member |
| DELETE | `/api/members/<id>` | Delete a member (blocked if has active issues) |

### Issue / Return
| Method | Endpoint | Description |
|---|---|---|
| GET | `/api/issues` | List all issue records |
| GET | `/api/issues/<id>` | Get a single issue record |
| POST | `/api/issues` | Issue a book to a member |
| POST | `/api/issues/<id>/return` | Return by issue ID |
| POST | `/api/return` | Return by book ID (finds active issue) |

### Reservations
| Method | Endpoint | Description |
|---|---|---|
| GET | `/api/reservations` | List active (Waiting) reservations |
| POST | `/api/reservations` | Add a reservation |
| POST | `/api/reservations/<id>/cancel` | Cancel a reservation |

### Utility
| Method | Endpoint | Description |
|---|---|---|
| GET | `/api/health` | Health check (DB connectivity) |

---

## DSA Implementations in `main.c`

| Structure / Algorithm | Implementation |
|---|---|
| **Singly Linked List** | Book catalog (`struct Node`), Member list (`struct MemberNode`), Issue records (`struct IssueRecord`) |
| **Singly Linked List (Queue)** | Reservation queue (`struct ReservationNode`) — FIFO |
| **Stack** | Generic integer stack with push / pop / peek |
| **Queue** | Generic integer queue with enqueue / dequeue |
| **Binary Search Tree (BST)** | Built from the book linked list; supports inorder, preorder, postorder traversal and search-by-ID |
| **Graph (Adjacency Matrix)** | Books as vertices, edges between books in the same category; BFS and DFS traversal |
| **Linear Search** | Search books by ID in the linked list |
| **Binary Search** | Search books by ID in a sorted array (Insertion Sort applied first) |
| **Bubble Sort** | Sort book array by ID |
| **Selection Sort** | Sort book array by ID |
| **Insertion Sort** | Sort book array by ID (also used as pre-sort for Binary Search) |
| **Smart Search** | Case-insensitive substring matching across ID, title, author, category |

### Integration boundary

The C program and the Flask API are **independent processes** that share the same MySQL database as the single source of truth. Both read and write to `library_db`:

- `main.c` uses the MySQL C API directly and is run as a terminal application.
- `api.py` uses `mysql-connector-python` and is run as the web backend.
- No subprocess calls are made between them (safe, no shell injection risk).
- To demonstrate DSA functionality in an evaluator session, run `./library_dsa` in one terminal and the web app in another.

---

## Known Limitations

1. **Authentication** is demo-only (client-side `localStorage` check, credentials `admin`/`admin123`). Not suitable for production.
2. **Book IDs** are assigned as `MAX(book_id) + 1` — not fully concurrency-safe under high simultaneous traffic (acceptable for a college project).
3. **Deletion policy**: Books and members with any historical records (even returned) are blocked from deletion by the MySQL FK constraints. This preserves transaction history.
4. The C program is interactive (stdin-based) and cannot be invoked from Flask without significant refactoring. It is demonstrated separately.

---

## Demonstration Guide (for Evaluators)

1. **Start MySQL** — ensure `library_db` is running.
2. **Start Flask** — run `bash start.sh` in the project directory.
3. **Open browser** — navigate to `http://127.0.0.1:5000`.
4. **Log in** with `admin` / `admin123`.
5. **Book Catalog tab** — add a book, edit it, search for it, then delete it.
6. **Members tab** — register a member, edit them, search.
7. **Issue / Return tab** — issue an existing book to a member, verify its status changes; then return it.
8. **Issue History tab** — confirm the transaction appears with correct dates and status.
9. **Reservation Queue tab** — add a reservation, verify FIFO ordering, cancel it.
10. **C DSA program** — open a terminal, run `./library_dsa`, log in with MySQL credentials, and demonstrate the linked list, BST, graph (BFS/DFS), and sorting menus.
