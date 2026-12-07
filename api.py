"""
Library Management System — Flask REST API
==========================================
Serves the frontend, handles all CRUD operations for books, members,
issue/return circulation, and reservations.

Environment variables required:
  LIBRARY_DB_USER     — MySQL username
  LIBRARY_DB_PASSWORD — MySQL password

Database: library_db
"""

import os
import logging
import math
from datetime import date, datetime
from flask import Flask, jsonify, send_from_directory, request, session

app = Flask(__name__, static_folder="front end", static_url_path="")
app.secret_key = os.environ.get("LIBRARY_SECRET_KEY", os.urandom(32))

logging.basicConfig(level=logging.INFO)

# ── Column limits matching the MySQL schema ──────────────────────────────────
MAX_TITLE    = 100
MAX_AUTHOR   = 100
MAX_CATEGORY = 50
MAX_NAME     = 100
MAX_EMAIL    = 100
MAX_PHONE    = 20


# ── Database connection ──────────────────────────────────────────────────────

def get_db_connection():
    """Return a new MySQL connection using environment credentials."""
    import mysql.connector
    return mysql.connector.connect(
        host="localhost",
        user=os.environ["LIBRARY_DB_USER"],
        password=os.environ["LIBRARY_DB_PASSWORD"],
        database="library_db",
        autocommit=False,
    )


def close_db(connection, cursor=None):
    """Safely close cursor and connection."""
    try:
        if cursor is not None:
            cursor.close()
    except Exception:
        pass
    try:
        if connection is not None and connection.is_connected():
            connection.close()
    except Exception:
        pass


# ── Input validation helpers ─────────────────────────────────────────────────

def validate_book_fields(data):
    """Return (title, author, category, error). error is None when valid."""
    title    = str(data.get("title",    "")).strip()
    author   = str(data.get("author",   "")).strip()
    category = str(data.get("category", "")).strip()

    if not title:
        return title, author, category, "Title is required"
    if not author:
        return title, author, category, "Author is required"
    if len(title) > MAX_TITLE:
        return title, author, category, f"Title must be at most {MAX_TITLE} characters"
    if len(author) > MAX_AUTHOR:
        return title, author, category, f"Author must be at most {MAX_AUTHOR} characters"
    if len(category) > MAX_CATEGORY:
        return title, author, category, f"Category must be at most {MAX_CATEGORY} characters"

    return title, author, category, None




def validate_purchase_price(value):
    """Return a positive purchase price as float, or an error message."""
    try:
        price = float(value)
        if not math.isfinite(price) or price <= 0:
            raise ValueError
        return round(price, 2), None
    except (TypeError, ValueError, OverflowError):
        return None, "Purchase price must be a positive number"



def validate_member_fields(data):
    """Return (name, email, phone, error). error is None when valid."""
    name  = str(data.get("name",  "")).strip()
    email = str(data.get("email", "")).strip()
    phone = str(data.get("phone", "")).strip()

    if not name:
        return name, email, phone, "Name is required"
    if len(name) > MAX_NAME:
        return name, email, phone, f"Name must be at most {MAX_NAME} characters"
    if email and len(email) > MAX_EMAIL:
        return name, email, phone, f"Email must be at most {MAX_EMAIL} characters"
    if email and "@" not in email:
        return name, email, phone, "Invalid email address"
    if phone and len(phone) > MAX_PHONE:
        return name, email, phone, f"Phone must be at most {MAX_PHONE} characters"

    return name, email, phone, None


def parse_date(value, field_name):
    """
    Parse a date string in DD-MM-YYYY or YYYY-MM-DD format.
    Returns (date_obj, error_message).
    """
    if not value:
        return None, f"{field_name} is required"

    value = str(value).strip()

    for fmt in ("%d-%m-%Y", "%Y-%m-%d"):
        try:
            return datetime.strptime(value, fmt).date(), None
        except ValueError:
            pass

    return None, f"{field_name} must be in DD-MM-YYYY or YYYY-MM-DD format"


# ── Static routes ────────────────────────────────────────────────────────────

@app.route("/")
def home():
    return send_from_directory("front end", "login.html")


# ── Health ───────────────────────────────────────────────────────────────────

@app.route("/api/health", methods=["GET"])
def health():
    try:
        conn = get_db_connection()
        cur  = conn.cursor()
        cur.execute("SELECT 1")
        cur.fetchone()
        close_db(conn, cur)
        return jsonify({"status": "ok", "message": "Library API is running", "db": "connected"})
    except Exception as exc:
        app.logger.error("Health check DB error: %s", exc)
        return jsonify({"status": "degraded", "message": "DB unavailable"}), 503


# ════════════════════════════════════════════════════════════════════════════
# BOOKS
# ════════════════════════════════════════════════════════════════════════════

@app.route("/api/books", methods=["GET"])
def get_books():
    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor(dictionary=True)
        cur.execute("""
            SELECT book_id, title, author, category, availability, purchase_price
            FROM books
            ORDER BY book_id
        """)
        rows = cur.fetchall()
        books = [
            {
                "id":        row["book_id"],
                "title":     row["title"],
                "author":    row["author"],
                "category":  row["category"] or "",
                "purchase_price": float(row["purchase_price"]) if row["purchase_price"] is not None else None,
                "available": (row["availability"] or "").lower() == "available",
            }
            for row in rows
        ]
        return jsonify(books)

    except Exception:
        app.logger.exception("Error loading books")
        return jsonify({"error": "Could not load books"}), 500
    finally:
        close_db(conn, cur)


@app.route("/api/books/<int:book_id>", methods=["GET"])
def get_book(book_id):
    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor(dictionary=True)
        cur.execute(
            "SELECT book_id, title, author, category, availability, purchase_price FROM books WHERE book_id = %s",
            (book_id,)
        )
        row = cur.fetchone()
        if row is None:
            return jsonify({"error": "Book not found"}), 404
        return jsonify({
            "id":        row["book_id"],
            "title":     row["title"],
            "author":    row["author"],
            "category":  row["category"] or "",
            "purchase_price": float(row["purchase_price"]) if row["purchase_price"] is not None else None,
            "available": (row["availability"] or "").lower() == "available",
        })
    except Exception:
        app.logger.exception("Error fetching book %s", book_id)
        return jsonify({"error": "Could not fetch book"}), 500
    finally:
        close_db(conn, cur)


@app.route("/api/books", methods=["POST"])
def add_book():
    data = request.get_json(silent=True) or {}
    title, author, category, error = validate_book_fields(data)
    if error:
        return jsonify({"error": error}), 400

    purchase_price, price_error = validate_purchase_price(data.get("purchase_price"))
    if price_error:
        return jsonify({"error": price_error}), 400

    conn = cur = None
    try:
        conn = get_db_connection()
        cur = conn.cursor()
        cur.execute("SELECT COALESCE(MAX(book_id), 0) + 1 FROM books")
        new_id = cur.fetchone()[0]
        cur.execute(
            """
            INSERT INTO books
                (book_id, title, author, category, availability, purchase_price)
            VALUES (%s, %s, %s, %s, 'Available', %s)
            """,
            (new_id, title, author, category or None, purchase_price)
        )
        conn.commit()
        return jsonify({"message": "Book added successfully", "id": new_id}), 201
    except Exception:
        if conn:
            conn.rollback()
        app.logger.exception("Error adding book")
        return jsonify({"error": "Could not save the book"}), 500
    finally:
        close_db(conn, cur)


@app.route("/api/books/<int:book_id>", methods=["PUT"])
def update_book(book_id):
    data = request.get_json(silent=True) or {}
    title, author, category, error = validate_book_fields(data)
    if error:
        return jsonify({"error": error}), 400

    purchase_price, price_error = validate_purchase_price(data.get("purchase_price"))
    if price_error:
        return jsonify({"error": price_error}), 400

    conn = cur = None
    try:
        conn = get_db_connection()
        cur = conn.cursor()
        cur.execute("SELECT book_id FROM books WHERE book_id = %s", (book_id,))
        if cur.fetchone() is None:
            return jsonify({"error": "Book not found"}), 404

        cur.execute(
            """
            UPDATE books
            SET title = %s, author = %s, category = %s, purchase_price = %s
            WHERE book_id = %s
            """,
            (title, author, category or None, purchase_price, book_id)
        )
        conn.commit()
        return jsonify({"message": "Book updated successfully", "id": book_id})
    except Exception:
        if conn:
            conn.rollback()
        app.logger.exception("Error updating book %s", book_id)
        return jsonify({"error": "Could not update the book"}), 500
    finally:
        close_db(conn, cur)


@app.route("/api/books/<int:book_id>", methods=["DELETE"])
def delete_book(book_id):
    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor()

        cur.execute("SELECT book_id, availability FROM books WHERE book_id = %s", (book_id,))
        row = cur.fetchone()
        if row is None:
            return jsonify({"error": "Book not found"}), 404

        # Check for active issues — block deletion
        cur.execute(
            "SELECT COUNT(*) FROM issue_records WHERE book_id = %s AND status = 'Issued'",
            (book_id,)
        )
        active_issues = cur.fetchone()[0]
        if active_issues > 0:
            return jsonify({"error": "Cannot delete a book that is currently issued"}), 409

        # Cancel waiting reservations before deletion
        cur.execute(
            "UPDATE reservations SET status = 'Cancelled' WHERE book_id = %s AND status = 'Waiting'",
            (book_id,)
        )

        cur.execute("DELETE FROM books WHERE book_id = %s", (book_id,))
        conn.commit()
        return jsonify({"message": "Book deleted successfully", "id": book_id})

    except Exception as exc:
        if conn:
            conn.rollback()
        import mysql.connector
        if isinstance(exc, mysql.connector.errors.IntegrityError):
            return jsonify({"error": "Cannot delete this book — it has historical issue or reservation records"}), 409
        app.logger.exception("Error deleting book %s", book_id)
        return jsonify({"error": "Could not delete the book"}), 500
    finally:
        close_db(conn, cur)


# ════════════════════════════════════════════════════════════════════════════
# MEMBERS
# ════════════════════════════════════════════════════════════════════════════

@app.route("/api/members", methods=["GET"])
def get_members():
    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor(dictionary=True)
        cur.execute("""
            SELECT member_id, member_name, email, phone
            FROM members
            ORDER BY member_id
        """)
        rows = cur.fetchall()
        members = [
            {
                "id":    row["member_id"],
                "name":  row["member_name"],
                "email": row["email"] or "",
                "phone": row["phone"] or "",
            }
            for row in rows
        ]
        return jsonify(members)

    except Exception:
        app.logger.exception("Error loading members")
        return jsonify({"error": "Could not load members"}), 500
    finally:
        close_db(conn, cur)


@app.route("/api/members/<int:member_id>", methods=["GET"])
def get_member(member_id):
    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor(dictionary=True)
        cur.execute(
            "SELECT member_id, member_name, email, phone FROM members WHERE member_id = %s",
            (member_id,)
        )
        row = cur.fetchone()
        if row is None:
            return jsonify({"error": "Member not found"}), 404
        return jsonify({
            "id":    row["member_id"],
            "name":  row["member_name"],
            "email": row["email"] or "",
            "phone": row["phone"] or "",
        })
    except Exception:
        app.logger.exception("Error fetching member %s", member_id)
        return jsonify({"error": "Could not fetch member"}), 500
    finally:
        close_db(conn, cur)


@app.route("/api/members", methods=["POST"])
def add_member():
    data = request.get_json(silent=True) or {}
    name, email, phone, error = validate_member_fields(data)
    if error:
        return jsonify({"error": error}), 400

    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor()

        cur.execute("SELECT COALESCE(MAX(member_id), 0) + 1 FROM members")
        new_id = cur.fetchone()[0]

        cur.execute(
            """
            INSERT INTO members (member_id, member_name, email, phone)
            VALUES (%s, %s, %s, %s)
            """,
            (new_id, name, email or None, phone or None)
        )
        conn.commit()
        return jsonify({"message": "Member registered successfully", "id": new_id}), 201

    except Exception:
        if conn:
            conn.rollback()
        app.logger.exception("Error adding member")
        return jsonify({"error": "Could not register the member"}), 500
    finally:
        close_db(conn, cur)


@app.route("/api/members/<int:member_id>", methods=["PUT"])
def update_member(member_id):
    data = request.get_json(silent=True) or {}
    name, email, phone, error = validate_member_fields(data)
    if error:
        return jsonify({"error": error}), 400

    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor()

        cur.execute("SELECT member_id FROM members WHERE member_id = %s", (member_id,))
        if cur.fetchone() is None:
            return jsonify({"error": "Member not found"}), 404

        cur.execute(
            """
            UPDATE members SET member_name = %s, email = %s, phone = %s
            WHERE member_id = %s
            """,
            (name, email or None, phone or None, member_id)
        )
        conn.commit()
        return jsonify({"message": "Member updated successfully", "id": member_id})

    except Exception:
        if conn:
            conn.rollback()
        app.logger.exception("Error updating member %s", member_id)
        return jsonify({"error": "Could not update the member"}), 500
    finally:
        close_db(conn, cur)


@app.route("/api/members/<int:member_id>", methods=["DELETE"])
def delete_member(member_id):
    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor()

        cur.execute("SELECT member_id FROM members WHERE member_id = %s", (member_id,))
        if cur.fetchone() is None:
            return jsonify({"error": "Member not found"}), 404

        # Block deletion if member has an active issue
        cur.execute(
            "SELECT COUNT(*) FROM issue_records WHERE member_id = %s AND status = 'Issued'",
            (member_id,)
        )
        if cur.fetchone()[0] > 0:
            return jsonify({"error": "Cannot delete a member who has active issued books"}), 409

        # Cancel member's waiting reservations first
        cur.execute(
            "UPDATE reservations SET status = 'Cancelled' WHERE member_id = %s AND status = 'Waiting'",
            (member_id,)
        )

        cur.execute("DELETE FROM members WHERE member_id = %s", (member_id,))
        conn.commit()
        return jsonify({"message": "Member deleted successfully", "id": member_id})

    except Exception as exc:
        if conn:
            conn.rollback()
        import mysql.connector
        if isinstance(exc, mysql.connector.errors.IntegrityError):
            return jsonify({"error": "Cannot delete this member — they have historical issue or reservation records"}), 409
        app.logger.exception("Error deleting member %s", member_id)
        return jsonify({"error": "Could not delete the member"}), 500
    finally:
        close_db(conn, cur)


# ════════════════════════════════════════════════════════════════════════════
# ISSUE / RETURN
# ════════════════════════════════════════════════════════════════════════════

@app.route("/api/issues", methods=["GET"])
def get_issues():
    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor(dictionary=True)
        cur.execute("""
            SELECT
                ir.issue_id,
                ir.book_id,
                b.title        AS book_title,
                ir.member_id,
                m.member_name  AS member_name,
                ir.issue_date,
                ir.return_date,
                ir.status
            FROM issue_records ir
            JOIN books   b ON b.book_id   = ir.book_id
            JOIN members m ON m.member_id = ir.member_id
            ORDER BY ir.issue_id DESC
        """)
        rows = cur.fetchall()
        issues = []
        for row in rows:
            issues.append({
                "issue_id":    row["issue_id"],
                "book_id":     row["book_id"],
                "book_title":  row["book_title"],
                "member_id":   row["member_id"],
                "member_name": row["member_name"],
                "issue_date":  str(row["issue_date"]) if row["issue_date"] else None,
                "return_date": str(row["return_date"]) if row["return_date"] else None,
                "status":      row["status"],
            })
        return jsonify(issues)

    except Exception:
        app.logger.exception("Error loading issues")
        return jsonify({"error": "Could not load issue records"}), 500
    finally:
        close_db(conn, cur)


@app.route("/api/issues/<int:issue_id>", methods=["GET"])
def get_issue(issue_id):
    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor(dictionary=True)
        cur.execute("""
            SELECT
                ir.issue_id, ir.book_id, b.title AS book_title,
                ir.member_id, m.member_name,
                ir.issue_date, ir.return_date, ir.status
            FROM issue_records ir
            JOIN books   b ON b.book_id   = ir.book_id
            JOIN members m ON m.member_id = ir.member_id
            WHERE ir.issue_id = %s
        """, (issue_id,))
        row = cur.fetchone()
        if row is None:
            return jsonify({"error": "Issue record not found"}), 404
        return jsonify({
            "issue_id":    row["issue_id"],
            "book_id":     row["book_id"],
            "book_title":  row["book_title"],
            "member_id":   row["member_id"],
            "member_name": row["member_name"],
            "issue_date":  str(row["issue_date"])  if row["issue_date"]  else None,
            "return_date": str(row["return_date"]) if row["return_date"] else None,
            "status":      row["status"],
        })
    except Exception:
        app.logger.exception("Error fetching issue %s", issue_id)
        return jsonify({"error": "Could not fetch issue record"}), 500
    finally:
        close_db(conn, cur)


@app.route("/api/issues", methods=["POST"])
def issue_book():
    data = request.get_json(silent=True) or {}

    book_id   = data.get("book_id")
    member_id = data.get("member_id")
    issue_date_raw = data.get("issue_date")

    if not book_id:
        return jsonify({"error": "book_id is required"}), 400
    if not member_id:
        return jsonify({"error": "member_id is required"}), 400

    issue_date, date_err = parse_date(issue_date_raw, "Issue date")
    if date_err:
        return jsonify({"error": date_err}), 400

    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor(dictionary=True)

        # Verify book exists and is available — use SELECT FOR UPDATE to lock
        cur.execute(
            "SELECT book_id, availability FROM books WHERE book_id = %s FOR UPDATE",
            (book_id,)
        )
        book = cur.fetchone()
        if book is None:
            return jsonify({"error": "Book not found"}), 404
        if (book["availability"] or "").lower() != "available":
            return jsonify({"error": "Book is not available — it is already issued"}), 409

        # Verify member exists
        cur.execute(
            "SELECT member_id FROM members WHERE member_id = %s",
            (member_id,)
        )
        if cur.fetchone() is None:
            return jsonify({"error": "Member not found"}), 404

        # Create issue record
        cur.execute(
            """
            INSERT INTO issue_records (book_id, member_id, issue_date, status)
            VALUES (%s, %s, %s, 'Issued')
            """,
            (book_id, member_id, issue_date)
        )
        issue_id = cur.lastrowid

        # Mark book as issued
        cur.execute(
            "UPDATE books SET availability = 'Issued' WHERE book_id = %s",
            (book_id,)
        )

        conn.commit()
        return jsonify({
            "message":    "Book issued successfully",
            "issue_id":   issue_id,
            "book_id":    book_id,
            "member_id":  member_id,
            "issue_date": str(issue_date),
        }), 201

    except Exception:
        if conn:
            conn.rollback()
        app.logger.exception("Error issuing book %s to member %s", book_id, member_id)
        return jsonify({"error": "Could not issue the book"}), 500
    finally:
        close_db(conn, cur)


@app.route("/api/issues/<int:issue_id>/return", methods=["POST"])
def return_book_by_issue_id(issue_id):
    data = request.get_json(silent=True) or {}
    return_date_raw = data.get("return_date")

    return_date, date_err = parse_date(return_date_raw, "Return date")
    if date_err:
        return jsonify({"error": date_err}), 400

    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor(dictionary=True)
      
        cur.execute(
            "SELECT issue_id, book_id, member_id, status FROM issue_records WHERE issue_id = %s FOR UPDATE",
            (issue_id,)
        )
        record = cur.fetchone()
        if record is None:
            return jsonify({"error": "Issue record not found"}), 404
        if record["status"] != "Issued":
            return jsonify({"error": "This book has already been returned"}), 409

        book_id = record["book_id"]

        # Mark as returned
        cur.execute(
            """
            UPDATE issue_records
            SET return_date = %s, status = 'Returned'
            WHERE issue_id = %s AND status = 'Issued'
            """,
            (return_date, issue_id)
        )
        
        
        if cur.rowcount != 1:
            conn.rollback()
            return jsonify({"error": "This book has already been returned"}), 409
        # Mark book available
        cur.execute(
            "UPDATE books SET availability = 'Available' WHERE book_id = %s",
            (book_id,)
        )

        conn.commit()
        return jsonify({
            "message":     "Book returned successfully",
            "issue_id":    issue_id,
            "book_id":     book_id,
            "return_date": str(return_date),
        })

    except Exception:
        if conn:
            conn.rollback()
        app.logger.exception("Error returning issue %s", issue_id)
        return jsonify({"error": "Could not process the return"}), 500
    finally:
        close_db(conn, cur)


@app.route("/api/return", methods=["POST"])
def return_book_by_book_id():
    """
    Convenience endpoint: return a book by book_id (finds the active issue).
    Accepts JSON: { book_id, return_date }
    """
    data = request.get_json(silent=True) or {}

    book_id = data.get("book_id")
    if not book_id:
        return jsonify({"error": "book_id is required"}), 400

    return_date_raw = data.get("return_date")
    return_date, date_err = parse_date(return_date_raw, "Return date")
    if date_err:
        return jsonify({"error": date_err}), 400

    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor(dictionary=True)

        # Lock the book row
        cur.execute(
            "SELECT book_id, availability FROM books WHERE book_id = %s FOR UPDATE",
            (book_id,)
        )
        book = cur.fetchone()
        if book is None:
            return jsonify({"error": "Book not found"}), 404
        if (book["availability"] or "").lower() == "available":
            return jsonify({"error": "This book is not currently issued"}), 409

        # Find the active issue record
        cur.execute(
            """
            SELECT issue_id FROM issue_records
            WHERE book_id = %s AND status = 'Issued'
            ORDER BY issue_id DESC
            LIMIT 1
            """,
            (book_id,)
        )
        issue_row = cur.fetchone()
        if issue_row is None:
            return jsonify({"error": "No active issue record found for this book"}), 404

        issue_id = issue_row["issue_id"]

        cur.execute(
            "UPDATE issue_records SET return_date = %s, status = 'Returned' WHERE issue_id = %s",
            (return_date, issue_id)
        )
        cur.execute(
            "UPDATE books SET availability = 'Available' WHERE book_id = %s",
            (book_id,)
        )

        conn.commit()
        return jsonify({
            "message":     "Book returned successfully",
            "issue_id":    issue_id,
            "book_id":     book_id,
            "return_date": str(return_date),
        })

    except Exception:
        if conn:
            conn.rollback()
        app.logger.exception("Error returning book %s", book_id)
        return jsonify({"error": "Could not process the return"}), 500
    finally:
        close_db(conn, cur)


# ════════════════════════════════════════════════════════════════════════════
# RESERVATIONS
# ════════════════════════════════════════════════════════════════════════════

@app.route("/api/reservations", methods=["GET"])
def get_reservations():
    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor(dictionary=True)
        cur.execute("""
            SELECT
                r.reservation_id,
                r.member_id,
                m.member_name,
                r.book_id,
                b.title AS book_title,
                r.reservation_date,
                r.status,
                ROW_NUMBER() OVER (
                    PARTITION BY r.book_id
                    ORDER BY r.reservation_id
                ) AS queue_position
            FROM reservations r
            JOIN members m ON m.member_id = r.member_id
            JOIN books   b ON b.book_id   = r.book_id
            WHERE r.status = 'Waiting'
            ORDER BY r.book_id, r.reservation_id
        """)
        rows = cur.fetchall()
        result = []
        for row in rows:
            result.append({
                "reservation_id":   row["reservation_id"],
                "member_id":        row["member_id"],
                "member_name":      row["member_name"],
                "book_id":          row["book_id"],
                "book_title":       row["book_title"],
                "reservation_date": str(row["reservation_date"]) if row["reservation_date"] else None,
                "status":           row["status"],
                "queue_position":   row["queue_position"],
            })
        return jsonify(result)

    except Exception:
        app.logger.exception("Error loading reservations")
        return jsonify({"error": "Could not load reservations"}), 500
    finally:
        close_db(conn, cur)


@app.route("/api/reservations/all", methods=["GET"])
def get_all_reservations():
    """Return reservations of all statuses for history view."""
    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor(dictionary=True)
        cur.execute("""
            SELECT
                r.reservation_id,
                r.member_id,
                m.member_name,
                r.book_id,
                b.title AS book_title,
                r.reservation_date,
                r.status
            FROM reservations r
            JOIN members m ON m.member_id = r.member_id
            JOIN books   b ON b.book_id   = r.book_id
            ORDER BY r.reservation_id DESC
        """)
        rows = cur.fetchall()
        result = []
        for row in rows:
            result.append({
                "reservation_id":   row["reservation_id"],
                "member_id":        row["member_id"],
                "member_name":      row["member_name"],
                "book_id":          row["book_id"],
                "book_title":       row["book_title"],
                "reservation_date": str(row["reservation_date"]) if row["reservation_date"] else None,
                "status":           row["status"],
            })
        return jsonify(result)

    except Exception:
        app.logger.exception("Error loading all reservations")
        return jsonify({"error": "Could not load reservations"}), 500
    finally:
        close_db(conn, cur)


@app.route("/api/reservations", methods=["POST"])
def add_reservation():
    data = request.get_json(silent=True) or {}

    member_id = data.get("member_id")
    book_id   = data.get("book_id")

    if not member_id:
        return jsonify({"error": "member_id is required"}), 400
    if not book_id:
        return jsonify({"error": "book_id is required"}), 400

    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor(dictionary=True)

        # Verify member and book exist
        cur.execute("SELECT member_id FROM members WHERE member_id = %s", (member_id,))
        if cur.fetchone() is None:
            return jsonify({"error": "Member not found"}), 404

        cur.execute("SELECT book_id FROM books WHERE book_id = %s", (book_id,))
        if cur.fetchone() is None:
            return jsonify({"error": "Book not found"}), 404

        # Prevent duplicate active reservation for same member + book
        cur.execute(
            """
            SELECT reservation_id FROM reservations
            WHERE member_id = %s AND book_id = %s AND status = 'Waiting'
            """,
            (member_id, book_id)
        )
        if cur.fetchone() is not None:
            return jsonify({"error": "This member already has an active reservation for this book"}), 409

        today = date.today()
        cur.execute(
            """
            INSERT INTO reservations (member_id, book_id, reservation_date, status)
            VALUES (%s, %s, %s, 'Waiting')
            """,
            (member_id, book_id, today)
        )
        reservation_id = cur.lastrowid
        conn.commit()
        return jsonify({
            "message":          "Reservation added successfully",
            "reservation_id":   reservation_id,
            "member_id":        member_id,
            "book_id":          book_id,
            "reservation_date": str(today),
        }), 201

    except Exception:
        if conn:
            conn.rollback()
        app.logger.exception("Error adding reservation for member %s book %s", member_id, book_id)
        return jsonify({"error": "Could not add reservation"}), 500
    finally:
        close_db(conn, cur)


@app.route("/api/reservations/<int:reservation_id>/cancel", methods=["POST"])
def cancel_reservation(reservation_id):
    conn = cur = None
    try:
        conn = get_db_connection()
        cur  = conn.cursor(dictionary=True)

        cur.execute(
            "SELECT reservation_id, status FROM reservations WHERE reservation_id = %s",
            (reservation_id,)
        )
        row = cur.fetchone()
        if row is None:
            return jsonify({"error": "Reservation not found"}), 404
        if row["status"] != "Waiting":
            return jsonify({"error": "Only waiting reservations can be cancelled"}), 409

        cur.execute(
            "UPDATE reservations SET status = 'Cancelled' WHERE reservation_id = %s",
            (reservation_id,)
        )
        conn.commit()
        return jsonify({"message": "Reservation cancelled", "reservation_id": reservation_id})

    except Exception:
        if conn:
            conn.rollback()
        app.logger.exception("Error cancelling reservation %s", reservation_id)
        return jsonify({"error": "Could not cancel reservation"}), 500
    finally:
        close_db(conn, cur)
        
        
# ════════════════════════════════════════════════════════════════════════════
# GREEDY BOOK PURCHASE PLANNER
# ════════════════════════════════════════════════════════════════════════════

@app.route("/api/greedy-planner", methods=["POST"])
def greedy_purchase_planner():
    data = request.get_json(silent=True) or {}
    try:
        budget = float(data.get("budget"))
        if not math.isfinite(budget) or budget <= 0:
            raise ValueError
    except (TypeError, ValueError, OverflowError):
        return jsonify({"error": "Budget must be a positive finite number"}), 400

    book_ids = data.get("book_ids")
    if not isinstance(book_ids, list) or not book_ids:
        return jsonify({"error": "Select at least one book"}), 400

    try:
        ids = [int(value) for value in book_ids]
        if any(value <= 0 for value in ids) or len(ids) != len(set(ids)):
            raise ValueError
    except (TypeError, ValueError, OverflowError):
        return jsonify({"error": "Selected book IDs are invalid or duplicated"}), 400

    conn = cur = None
    try:
        conn = get_db_connection()
        cur = conn.cursor(dictionary=True)
        placeholders = ", ".join(["%s"] * len(ids))
        cur.execute(f"""
            SELECT
                b.book_id, b.title, b.author, b.purchase_price,
                COUNT(i.issue_id) AS borrowing_count
            FROM books b
            LEFT JOIN issue_records i
                ON i.book_id = b.book_id
                AND i.issue_date >= DATE_SUB(CURDATE(), INTERVAL 6 MONTH)
                AND i.issue_date <= CURDATE()
            WHERE b.book_id IN ({placeholders})
            GROUP BY b.book_id, b.title, b.author, b.purchase_price
            ORDER BY b.book_id
        """, tuple(ids))
        rows = cur.fetchall()
        found_ids = {row["book_id"] for row in rows}
        missing = sorted(set(ids) - found_ids)
        if missing:
            return jsonify({"error": f"Book ID(s) not found: {', '.join(map(str, missing))}"}), 404

        candidates = []
        for row in rows:
            if row["purchase_price"] is None or float(row["purchase_price"]) <= 0:
                return jsonify({
                    "error": f"Please add a valid purchase price for Book ID {row['book_id']} ({row['title']}) before planning."
                }), 400
            borrow_count = int(row["borrowing_count"])
            priority = borrow_count + 1  # baseline priority ensures never-borrowed books remain eligible
            cost = float(row["purchase_price"])
            candidates.append({
                "book_id": row["book_id"],
                "title": row["title"],
                "author": row["author"],
                "cost": cost,
                "borrowing_count": borrow_count,
                "priority": priority,
                "ratio": priority / cost
            })

        candidates.sort(key=lambda book: book["ratio"], reverse=True)
        remaining_budget = budget
        selected, skipped = [], []
        for book in candidates:
            if book["cost"] <= remaining_budget:
                selected.append(book)
                remaining_budget = round(remaining_budget - book["cost"], 2)
            else:
                skipped.append(book)

        return jsonify({
            "algorithm": "Greedy",
            "budget": round(budget, 2),
            "total_cost": round(budget - remaining_budget, 2),
            "remaining_budget": round(remaining_budget, 2),
            "selected_count": len(selected),
            "total_books": len(candidates),
            "selected_books": selected,
            "skipped_books": skipped,
            "note": "Priority = borrowing count in the last six months + 1. Books with more recent borrowing activity receive higher priority. The +1 baseline keeps books with no recent borrowing eligible. Greedy is a heuristic and may not find the globally optimal combination."
        })
    except Exception:
        app.logger.exception("Error running greedy purchase planner")
        return jsonify({"error": "Could not calculate the purchase plan"}), 500
    finally:
        close_db(conn, cur)


# ════════════════════════════════════════════════════════════════════════════
# SERVER STARTUP
# ════════════════════════════════════════════════════════════════════════════

if __name__ == "__main__":
    app.run(host="127.0.0.1", port=5000, debug=False)
