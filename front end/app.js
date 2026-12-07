/* ============================================================
   Library Management System — Frontend Application
   Connects the dashboard UI to the Flask REST API.
   ============================================================ */

// Auth Guard — redirect unauthenticated users immediately
if (localStorage.getItem("isLoggedIn") !== "true") {
  window.location.replace("login.html");
}

document.addEventListener("DOMContentLoaded", () => {

  /* ── Utilities ─────────────────────────────────────────── */

  function escapeHtml(value) {
    return String(value ?? "")
      .replace(/&/g, "&amp;")
      .replace(/</g, "&lt;")
      .replace(/>/g, "&gt;")
      .replace(/"/g, "&quot;")
      .replace(/'/g, "&#39;");
  }

  function todayDDMMYYYY() {
    const d = new Date();
    const dd = String(d.getDate()).padStart(2, "0");
    const mm = String(d.getMonth() + 1).padStart(2, "0");
    const yyyy = d.getFullYear();
    return `${dd}-${mm}-${yyyy}`;
  }

  /** Show a message in a form-msg element. type: "success" | "error" */
  function showMsg(elementId, text, type = "error") {
    const el = document.getElementById(elementId);
    if (!el) return;
    el.textContent = text;
    el.className = "form-msg " + type;
    el.style.display = "block";
  }

  function hideMsg(elementId) {
    const el = document.getElementById(elementId);
    if (el) el.style.display = "none";
  }

  /* ── Sign Out ──────────────────────────────────────────── */

  const logoutBtn = document.getElementById("logoutBtn");
  if (logoutBtn) {
    logoutBtn.addEventListener("click", () => {
      localStorage.removeItem("isLoggedIn");
      window.location.replace("login.html");
    });
  }

  /* ── Tab Switching ─────────────────────────────────────── */

  const tabBtns     = document.querySelectorAll(".tab-btn");
  const tabSections = document.querySelectorAll(".tab-section");

  tabBtns.forEach(btn => {
    btn.addEventListener("click", () => {
      tabBtns.forEach(b => b.classList.remove("active"));
      tabSections.forEach(s => s.classList.remove("active"));

      btn.classList.add("active");
      const target = document.getElementById(btn.dataset.tab);
      if (target) target.classList.add("active");

      // Lazy-load on first visit to each tab
      const tab = btn.dataset.tab;
      if (tab === "members"      && members.length === 0)      loadMembers();
      if (tab === "history"      && issues.length  === 0)      loadHistory();
      if (tab === "reservations" && reservations.length === 0) loadReservations();
    });
  });

  /* ════════════════════════════════════════════════════════
     BOOKS
  ════════════════════════════════════════════════════════ */

  let books = [];

  const bookTableBody  = document.getElementById("bookTableBody");
  const bookLoadingMsg = document.getElementById("bookLoadingMsg");
  const bookEmptyMsg   = document.getElementById("bookEmptyMsg");

  function renderBooks(list) {
    if (bookLoadingMsg) bookLoadingMsg.style.display = "none";

    if (list.length === 0) {
      bookTableBody.innerHTML = "";
      if (bookEmptyMsg) bookEmptyMsg.style.display = "block";
      return;
    }

    if (bookEmptyMsg) bookEmptyMsg.style.display = "none";

    bookTableBody.innerHTML = list.map(b => `
      <tr>
        <td>#${escapeHtml(b.id)}</td>
        <td><strong>${escapeHtml(b.title)}</strong></td>
        <td>${escapeHtml(b.author)}</td>
        <td>${escapeHtml(b.category)}</td>
        <td>₹${b.purchase_price == null ? "—" : Number(b.purchase_price).toFixed(2)}</td>
        <td><span class="badge ${b.available ? "available" : "issued"}">${b.available ? "Available" : "Issued"}</span></td>
        <td>
          <button class="btn-secondary" onclick="openEditBook(${b.id})">Edit</button>
          <button class="btn-secondary" onclick="deleteBook(${b.id})">Remove</button>
        </td>
      </tr>
    `).join("");
  }

  async function loadBooks() {
    if (bookLoadingMsg) bookLoadingMsg.style.display = "block";
    if (bookEmptyMsg)   bookEmptyMsg.style.display   = "none";

    try {
      const res = await fetch("/api/books");
      if (!res.ok) throw new Error("Server error " + res.status);
      books = await res.json();
      renderBooks(books);
    } catch (err) {
      console.error("loadBooks:", err);
      if (bookLoadingMsg) bookLoadingMsg.style.display = "none";
      bookTableBody.innerHTML =
        '<tr><td colspan="7" class="error-row">Unable to load books. Check that the API is running.</td></tr>';
    }
  }

  loadBooks();

  /* ── Book Search ───────────────────────────────────────── */

  document.getElementById("catalogSearch").addEventListener("input", e => {
    const q = e.target.value.toLowerCase();
    if (!q) {
      renderBooks(books);
      return;
    }
    renderBooks(books.filter(b =>
      b.title.toLowerCase().includes(q) ||
      b.author.toLowerCase().includes(q) ||
      b.category.toLowerCase().includes(q) ||
      String(b.id).includes(q)
    ));
  });

  /* ── Delete Book ───────────────────────────────────────── */

  async function deleteBook(bookId) {
    if (!confirm(`Delete Book #${bookId}? This cannot be undone.`)) return;

    try {
      const res    = await fetch(`/api/books/${bookId}`, { method: "DELETE" });
      const result = await res.json();
      if (!res.ok) throw new Error(result.error || "Delete failed");
      await loadBooks();
      alert("Book deleted successfully.");
    } catch (err) {
      alert(err.message || "Could not delete the book.");
    }
  }
  window.deleteBook = deleteBook;

  /* ── Add Book Modal ────────────────────────────────────── */

  const modalBackdrop = document.getElementById("modalBackdrop");

  document.getElementById("openAddBookModal").addEventListener("click", () => {
    document.getElementById("newBookTitle").value    = "";
    document.getElementById("newBookAuthor").value   = "";
    document.getElementById("newBookCategory").value = "";
    document.getElementById("newBookPrice").value = "";
    hideMsg("addBookMsg");
    modalBackdrop.classList.add("show");
  });

  document.getElementById("closeModalBtn").addEventListener("click", () => {
    modalBackdrop.classList.remove("show");
  });

  document.getElementById("saveBookBtn").addEventListener("click", async () => {
    const title    = document.getElementById("newBookTitle").value.trim();
    const author   = document.getElementById("newBookAuthor").value.trim();
    const category = document.getElementById("newBookCategory").value.trim();
    const purchase_price = Number(document.getElementById("newBookPrice").value);

    if (!title || !author) {
      showMsg("addBookMsg", "Title and author are required.", "error");
      return;
    }

    if (!Number.isFinite(purchase_price) || purchase_price <= 0) {
      showMsg("addBookMsg", "Enter a valid purchase price greater than zero.", "error");
      return;
    }

    const btn = document.getElementById("saveBookBtn");
    btn.disabled = true;
    hideMsg("addBookMsg");

    try {
      const res    = await fetch("/api/books", {
        method:  "POST",
        headers: { "Content-Type": "application/json" },
        body:    JSON.stringify({ title, author, category, purchase_price }),
      });
      const result = await res.json();
      if (!res.ok) throw new Error(result.error || "Failed to save book.");

      await loadBooks();
      modalBackdrop.classList.remove("show");
      alert(`Book saved! Assigned ID: ${result.id}`);
    } catch (err) {
      showMsg("addBookMsg", err.message || "Could not save book.", "error");
    } finally {
      btn.disabled = false;
    }
  });

  /* ── Edit Book Modal ───────────────────────────────────── */

  const editModalBackdrop = document.getElementById("editModalBackdrop");

  function openEditBook(bookId) {
    const book = books.find(b => b.id === bookId);
    if (!book) { alert("Book not found — please refresh."); return; }

    document.getElementById("editBookId").value       = book.id;
    document.getElementById("editBookTitle").value    = book.title;
    document.getElementById("editBookAuthor").value   = book.author;
    document.getElementById("editBookCategory").value = book.category;
    document.getElementById("editBookPrice").value = book.purchase_price ?? "";
    hideMsg("editBookMsg");
    editModalBackdrop.classList.add("show");
  }
  window.openEditBook = openEditBook;

  document.getElementById("closeEditModalBtn").addEventListener("click", () => {
    editModalBackdrop.classList.remove("show");
  });

  document.getElementById("updateBookBtn").addEventListener("click", async () => {
    const id       = document.getElementById("editBookId").value;
    const title    = document.getElementById("editBookTitle").value.trim();
    const author   = document.getElementById("editBookAuthor").value.trim();
    const category = document.getElementById("editBookCategory").value.trim();
    const purchase_price = Number(document.getElementById("editBookPrice").value);

    if (!title || !author) {
      showMsg("editBookMsg", "Title and author are required.", "error");
      return;
    }

    if (!Number.isFinite(purchase_price) || purchase_price <= 0) {
      showMsg("editBookMsg", "Enter a valid purchase price greater than zero.", "error");
      return;
    }

    const btn = document.getElementById("updateBookBtn");
    btn.disabled = true;
    hideMsg("editBookMsg");

    try {
      const res    = await fetch(`/api/books/${id}`, {
        method:  "PUT",
        headers: { "Content-Type": "application/json" },
        body:    JSON.stringify({ title, author, category, purchase_price }),
      });
      const result = await res.json();
      if (!res.ok) throw new Error(result.error || "Failed to update book.");

      await loadBooks();
      editModalBackdrop.classList.remove("show");
      alert("Book updated successfully.");
    } catch (err) {
      showMsg("editBookMsg", err.message || "Could not update book.", "error");
    } finally {
      btn.disabled = false;
    }
  });

  /* ════════════════════════════════════════════════════════
     MEMBERS
  ════════════════════════════════════════════════════════ */

  let members = [];

  const memberTableBody  = document.getElementById("memberTableBody");
  const memberLoadingMsg = document.getElementById("memberLoadingMsg");
  const memberEmptyMsg   = document.getElementById("memberEmptyMsg");

  function renderMembers(list) {
    if (memberLoadingMsg) memberLoadingMsg.style.display = "none";

    if (list.length === 0) {
      memberTableBody.innerHTML = "";
      if (memberEmptyMsg) memberEmptyMsg.style.display = "block";
      return;
    }

    if (memberEmptyMsg) memberEmptyMsg.style.display = "none";

    memberTableBody.innerHTML = list.map(m => `
      <tr>
        <td>#${escapeHtml(m.id)}</td>
        <td><strong>${escapeHtml(m.name)}</strong></td>
        <td>${escapeHtml(m.email)}</td>
        <td>${escapeHtml(m.phone)}</td>
        <td>
          <button class="btn-secondary" onclick="openEditMember(${m.id})">Edit</button>
          <button class="btn-secondary" onclick="deleteMember(${m.id})">Remove</button>
        </td>
      </tr>
    `).join("");
  }

  async function loadMembers() {
    if (memberLoadingMsg) memberLoadingMsg.style.display = "block";
    if (memberEmptyMsg)   memberEmptyMsg.style.display   = "none";

    try {
      const res = await fetch("/api/members");
      if (!res.ok) throw new Error("Server error " + res.status);
      members = await res.json();
      renderMembers(members);
    } catch (err) {
      console.error("loadMembers:", err);
      if (memberLoadingMsg) memberLoadingMsg.style.display = "none";
      memberTableBody.innerHTML =
        '<tr><td colspan="5" class="error-row">Unable to load members.</td></tr>';
    }
  }

  /* ── Member Search ─────────────────────────────────────── */

  document.getElementById("memberSearch").addEventListener("input", e => {
    const q = e.target.value.toLowerCase();
    if (!q) { renderMembers(members); return; }
    renderMembers(members.filter(m =>
      m.name.toLowerCase().includes(q) ||
      m.email.toLowerCase().includes(q) ||
      m.phone.includes(q) ||
      String(m.id).includes(q)
    ));
  });

  /* ── Delete Member ─────────────────────────────────────── */

  async function deleteMember(memberId) {
    if (!confirm(`Delete Member #${memberId}? Active issues will block this action.`)) return;

    try {
      const res    = await fetch(`/api/members/${memberId}`, { method: "DELETE" });
      const result = await res.json();
      if (!res.ok) throw new Error(result.error || "Delete failed");
      await loadMembers();
      alert("Member deleted successfully.");
    } catch (err) {
      alert(err.message || "Could not delete the member.");
    }
  }
  window.deleteMember = deleteMember;

  /* ── Add Member Modal ──────────────────────────────────── */

  const addMemberModalBackdrop = document.getElementById("addMemberModalBackdrop");

  document.getElementById("openAddMemberModal").addEventListener("click", () => {
    document.getElementById("newMemberName").value  = "";
    document.getElementById("newMemberEmail").value = "";
    document.getElementById("newMemberPhone").value = "";
    hideMsg("addMemberMsg");
    addMemberModalBackdrop.classList.add("show");
  });

  document.getElementById("closeAddMemberModalBtn").addEventListener("click", () => {
    addMemberModalBackdrop.classList.remove("show");
  });

  document.getElementById("saveMemberBtn").addEventListener("click", async () => {
    const name  = document.getElementById("newMemberName").value.trim();
    const email = document.getElementById("newMemberEmail").value.trim();
    const phone = document.getElementById("newMemberPhone").value.trim();

    if (!name) { showMsg("addMemberMsg", "Name is required.", "error"); return; }

    const btn = document.getElementById("saveMemberBtn");
    btn.disabled = true;
    hideMsg("addMemberMsg");

    try {
      const res    = await fetch("/api/members", {
        method:  "POST",
        headers: { "Content-Type": "application/json" },
        body:    JSON.stringify({ name, email, phone }),
      });
      const result = await res.json();
      if (!res.ok) throw new Error(result.error || "Failed to register member.");

      await loadMembers();
      addMemberModalBackdrop.classList.remove("show");
      alert(`Member registered! Assigned ID: ${result.id}`);
    } catch (err) {
      showMsg("addMemberMsg", err.message || "Could not register member.", "error");
    } finally {
      btn.disabled = false;
    }
  });

  /* ── Edit Member Modal ─────────────────────────────────── */

  const editMemberModalBackdrop = document.getElementById("editMemberModalBackdrop");

  function openEditMember(memberId) {
    const m = members.find(x => x.id === memberId);
    if (!m) { alert("Member not found — please refresh."); return; }

    document.getElementById("editMemberId").value    = m.id;
    document.getElementById("editMemberName").value  = m.name;
    document.getElementById("editMemberEmail").value = m.email;
    document.getElementById("editMemberPhone").value = m.phone;
    hideMsg("editMemberMsg");
    editMemberModalBackdrop.classList.add("show");
  }
  window.openEditMember = openEditMember;

  document.getElementById("closeEditMemberModalBtn").addEventListener("click", () => {
    editMemberModalBackdrop.classList.remove("show");
  });

  document.getElementById("updateMemberBtn").addEventListener("click", async () => {
    const id    = document.getElementById("editMemberId").value;
    const name  = document.getElementById("editMemberName").value.trim();
    const email = document.getElementById("editMemberEmail").value.trim();
    const phone = document.getElementById("editMemberPhone").value.trim();

    if (!name) { showMsg("editMemberMsg", "Name is required.", "error"); return; }

    const btn = document.getElementById("updateMemberBtn");
    btn.disabled = true;
    hideMsg("editMemberMsg");

    try {
      const res    = await fetch(`/api/members/${id}`, {
        method:  "PUT",
        headers: { "Content-Type": "application/json" },
        body:    JSON.stringify({ name, email, phone }),
      });
      const result = await res.json();
      if (!res.ok) throw new Error(result.error || "Failed to update member.");

      await loadMembers();
      editMemberModalBackdrop.classList.remove("show");
      alert("Member updated successfully.");
    } catch (err) {
      showMsg("editMemberMsg", err.message || "Could not update member.", "error");
    } finally {
      btn.disabled = false;
    }
  });

  /* ════════════════════════════════════════════════════════
     ISSUE / RETURN
  ════════════════════════════════════════════════════════ */

  // Pre-fill today's date
  const issueDateInput  = document.getElementById("issueDate");
  const returnDateInput = document.getElementById("returnDate");
  if (issueDateInput)  issueDateInput.value  = todayDDMMYYYY();
  if (returnDateInput) returnDateInput.value = todayDDMMYYYY();

  /* ── Issue Book ────────────────────────────────────────── */

  document.getElementById("submitIssueBtn").addEventListener("click", async () => {
    const bookId   = document.getElementById("issueBookId").value.trim();
    const memberId = document.getElementById("issueMemberId").value.trim();
    const issueDate = document.getElementById("issueDate").value.trim();

    hideMsg("issueMsg");

    if (!bookId)    { showMsg("issueMsg", "Book ID is required.", "error");   return; }
    if (!memberId)  { showMsg("issueMsg", "Member ID is required.", "error"); return; }
    if (!issueDate) { showMsg("issueMsg", "Issue date is required.", "error"); return; }

    const btn = document.getElementById("submitIssueBtn");
    btn.disabled = true;

    try {
      const res = await fetch("/api/issues", {
        method:  "POST",
        headers: { "Content-Type": "application/json" },
        body:    JSON.stringify({ book_id: Number(bookId), member_id: Number(memberId), issue_date: issueDate }),
      });
      const result = await res.json();
      if (!res.ok) throw new Error(result.error || "Issue failed.");

      showMsg("issueMsg", `✓ Book issued! Issue ID: ${result.issue_id}`, "success");

      // Refresh books and history
      await loadBooks();
      await loadHistory();

    } catch (err) {
      showMsg("issueMsg", err.message || "Could not issue the book.", "error");
    } finally {
      btn.disabled = false;
    }
  });

  /* ── Return Book ───────────────────────────────────────── */

  document.getElementById("submitReturnBtn").addEventListener("click", async () => {
    const bookId     = document.getElementById("returnBookId").value.trim();
    const returnDate = document.getElementById("returnDate").value.trim();

    hideMsg("returnMsg");

    if (!bookId)     { showMsg("returnMsg", "Book ID is required.", "error");    return; }
    if (!returnDate) { showMsg("returnMsg", "Return date is required.", "error"); return; }

    const btn = document.getElementById("submitReturnBtn");
    btn.disabled = true;

    try {
      const res = await fetch("/api/return", {
        method:  "POST",
        headers: { "Content-Type": "application/json" },
        body:    JSON.stringify({ book_id: Number(bookId), return_date: returnDate }),
      });
      const result = await res.json();
      if (!res.ok) throw new Error(result.error || "Return failed.");

      showMsg("returnMsg", `✓ Book returned successfully! Issue ID: ${result.issue_id}`, "success");

      // Refresh books and history
      await loadBooks();
      await loadHistory();

    } catch (err) {
      showMsg("returnMsg", err.message || "Could not process the return.", "error");
    } finally {
      btn.disabled = false;
    }
  });

  /* ════════════════════════════════════════════════════════
     ISSUE HISTORY
  ════════════════════════════════════════════════════════ */

  let issues = [];

  const historyTableBody  = document.getElementById("historyTableBody");
  const historyLoadingMsg = document.getElementById("historyLoadingMsg");
  const historyEmptyMsg   = document.getElementById("historyEmptyMsg");

  function renderHistory(list) {
    if (historyLoadingMsg) historyLoadingMsg.style.display = "none";

    if (list.length === 0) {
      historyTableBody.innerHTML = "";
      if (historyEmptyMsg) historyEmptyMsg.style.display = "block";
      return;
    }

    if (historyEmptyMsg) historyEmptyMsg.style.display = "none";

    historyTableBody.innerHTML = list.map(r => `
      <tr>
        <td>#${escapeHtml(r.issue_id)}</td>
        <td>${escapeHtml(r.book_title)} <small style="color:#888">#${escapeHtml(r.book_id)}</small></td>
        <td>${escapeHtml(r.member_name)} <small style="color:#888">#${escapeHtml(r.member_id)}</small></td>
        <td>${escapeHtml(r.issue_date || "—")}</td>
        <td>${escapeHtml(r.return_date || "—")}</td>
        <td><span class="badge ${r.status === "Issued" ? "issued" : "available"}">${escapeHtml(r.status)}</span></td>
      </tr>
    `).join("");
  }

  async function loadHistory() {
    if (historyLoadingMsg) historyLoadingMsg.style.display = "block";
    if (historyEmptyMsg)   historyEmptyMsg.style.display   = "none";

    try {
      const res = await fetch("/api/issues");
      if (!res.ok) throw new Error("Server error " + res.status);
      issues = await res.json();
      renderHistory(issues);
    } catch (err) {
      console.error("loadHistory:", err);
      if (historyLoadingMsg) historyLoadingMsg.style.display = "none";
      historyTableBody.innerHTML =
        '<tr><td colspan="6" class="error-row">Unable to load issue history.</td></tr>';
    }
  }

  /* ── History Search ────────────────────────────────────── */

  document.getElementById("historySearch").addEventListener("input", e => {
    const q = e.target.value.toLowerCase();
    if (!q) { renderHistory(issues); return; }
    renderHistory(issues.filter(r =>
      String(r.book_id).includes(q) ||
      String(r.member_id).includes(q) ||
      (r.book_title  || "").toLowerCase().includes(q) ||
      (r.member_name || "").toLowerCase().includes(q) ||
      (r.status      || "").toLowerCase().includes(q)
    ));
  });

  /* ════════════════════════════════════════════════════════
     RESERVATIONS
  ════════════════════════════════════════════════════════ */

  let reservations = [];

  const reservationTableBody  = document.getElementById("reservationTableBody");
  const reservationLoadingMsg = document.getElementById("reservationLoadingMsg");
  const reservationEmptyMsg   = document.getElementById("reservationEmptyMsg");

  function renderReservations(list) {
    if (reservationLoadingMsg) reservationLoadingMsg.style.display = "none";

    if (list.length === 0) {
      reservationTableBody.innerHTML = "";
      if (reservationEmptyMsg) reservationEmptyMsg.style.display = "block";
      return;
    }

    if (reservationEmptyMsg) reservationEmptyMsg.style.display = "none";

    reservationTableBody.innerHTML = list.map(r => `
      <tr>
        <td>#${escapeHtml(r.queue_position)}</td>
        <td>#${escapeHtml(r.reservation_id)}</td>
        <td><strong>${escapeHtml(r.member_name)}</strong></td>
        <td>#${escapeHtml(r.member_id)}</td>
        <td>${escapeHtml(r.book_title)} <small style="color:#888">#${escapeHtml(r.book_id)}</small></td>
        <td>${escapeHtml(r.reservation_date || "—")}</td>
        <td>
          <button class="btn-secondary" onclick="cancelReservation(${r.reservation_id})">Cancel</button>
        </td>
      </tr>
    `).join("");
  }

  async function loadReservations() {
    if (reservationLoadingMsg) reservationLoadingMsg.style.display = "block";
    if (reservationEmptyMsg)   reservationEmptyMsg.style.display   = "none";

    try {
      const res = await fetch("/api/reservations");
      if (!res.ok) throw new Error("Server error " + res.status);
      reservations = await res.json();
      renderReservations(reservations);
    } catch (err) {
      console.error("loadReservations:", err);
      if (reservationLoadingMsg) reservationLoadingMsg.style.display = "none";
      reservationTableBody.innerHTML =
        '<tr><td colspan="7" class="error-row">Unable to load reservations.</td></tr>';
    }
  }

  /* ── Cancel Reservation ────────────────────────────────── */

  async function cancelReservation(reservationId) {
    if (!confirm(`Cancel Reservation #${reservationId}?`)) return;

    try {
      const res    = await fetch(`/api/reservations/${reservationId}/cancel`, { method: "POST" });
      const result = await res.json();
      if (!res.ok) throw new Error(result.error || "Cancel failed.");
      await loadReservations();
      alert("Reservation cancelled.");
    } catch (err) {
      alert(err.message || "Could not cancel the reservation.");
    }
  }
  window.cancelReservation = cancelReservation;

  /* ── Add Reservation Modal ─────────────────────────────── */

  const reserveModalBackdrop = document.getElementById("reserveModalBackdrop");

  document.getElementById("openReserveModal").addEventListener("click", () => {
    document.getElementById("reserveMemberId").value = "";
    document.getElementById("reserveBookId").value   = "";
    hideMsg("reserveMsg");
    reserveModalBackdrop.classList.add("show");
  });

  document.getElementById("closeReserveModalBtn").addEventListener("click", () => {
    reserveModalBackdrop.classList.remove("show");
  });

  document.getElementById("saveReservationBtn").addEventListener("click", async () => {
    const memberId = document.getElementById("reserveMemberId").value.trim();
    const bookId   = document.getElementById("reserveBookId").value.trim();

    if (!memberId) { showMsg("reserveMsg", "Member ID is required.", "error"); return; }
    if (!bookId)   { showMsg("reserveMsg", "Book ID is required.", "error");   return; }

    const btn = document.getElementById("saveReservationBtn");
    btn.disabled = true;
    hideMsg("reserveMsg");

    try {
      const res = await fetch("/api/reservations", {
        method:  "POST",
        headers: { "Content-Type": "application/json" },
        body:    JSON.stringify({ member_id: Number(memberId), book_id: Number(bookId) }),
      });
      const result = await res.json();
      if (!res.ok) throw new Error(result.error || "Failed to add reservation.");

      await loadReservations();
      reserveModalBackdrop.classList.remove("show");
      alert(`Reservation added! Reservation ID: ${result.reservation_id}`);
    } catch (err) {
      showMsg("reserveMsg", err.message || "Could not add reservation.", "error");
    } finally {
      btn.disabled = false;
    }
  });

  /* ── Close modals on backdrop click ─────────────────────── */

  [
    { backdrop: "modalBackdrop",          modal: "bookModal"         },
    { backdrop: "editModalBackdrop",      modal: "editBookModal"     },
    { backdrop: "addMemberModalBackdrop", modal: "addMemberModal"    },
    { backdrop: "editMemberModalBackdrop",modal: "editMemberModal"   },
    { backdrop: "reserveModalBackdrop",   modal: "reserveModal"      },
  ].forEach(({ backdrop, modal }) => {
    const bd = document.getElementById(backdrop);
    const md = document.getElementById(modal);
    if (bd && md) {
      bd.addEventListener("click", e => {
        if (e.target === bd) bd.classList.remove("show");
      });
    }
  });
  
  
    /* ════════════════════════════════════════════════════════
     GREEDY PURCHASE PLANNER
  ════════════════════════════════════════════════════════ */

  const plannerBookTableBody = document.getElementById("plannerBookTableBody");
  const plannerBudget = document.getElementById("plannerBudget");
  const plannerLoadingMsg = document.getElementById("plannerLoadingMsg");
  const plannerEmptyMsg = document.getElementById("plannerEmptyMsg");
  const runGreedyPlannerBtn = document.getElementById("runGreedyPlannerBtn");

  function renderPlannerBooks() {
    if (!plannerBookTableBody) return;
    if (plannerLoadingMsg) plannerLoadingMsg.style.display = "none";

    if (!books.length) {
      plannerBookTableBody.innerHTML = "";
      if (plannerEmptyMsg) plannerEmptyMsg.style.display = "block";
      return;
    }
    if (plannerEmptyMsg) plannerEmptyMsg.style.display = "none";

    plannerBookTableBody.innerHTML = books.map(book => `
      <tr>
        <td><input type="checkbox" class="planner-book-check" value="${escapeHtml(book.id)}"
          ${book.purchase_price == null || Number(book.purchase_price) <= 0 ? "disabled" : ""}></td>
        <td>#${escapeHtml(book.id)}</td>
        <td>${escapeHtml(book.title)}</td>
        <td>${escapeHtml(book.author)}</td>
        <td>${book.purchase_price == null ? '<span class="error-row">Price not set</span>' : `₹${Number(book.purchase_price).toFixed(2)}`}</td>
        <td class="planner-borrow-count">Calculated when plan is generated</td>
        <td>Automatic</td>
      </tr>
    `).join("");
  }

  const greedyTabBtn = document.querySelector('.tab-btn[data-tab="greedy"]');
  if (greedyTabBtn) greedyTabBtn.addEventListener("click", renderPlannerBooks);

  if (runGreedyPlannerBtn) {
    runGreedyPlannerBtn.addEventListener("click", async () => {
      const budget = Number(plannerBudget.value);
      const errorMsg = document.getElementById("plannerErrorMsg");
      const results = document.getElementById("plannerResults");
      errorMsg.style.display = "none";
      results.style.display = "none";

      if (!Number.isFinite(budget) || budget <= 0) {
        errorMsg.textContent = "Please enter a valid positive budget.";
        errorMsg.style.display = "block";
        return;
      }

      const selectedRows = [...plannerBookTableBody.querySelectorAll(".planner-book-check:checked")];
      if (!selectedRows.length) {
        errorMsg.textContent = "Please select at least one book.";
        errorMsg.style.display = "block";
        return;
      }

      const book_ids = selectedRows.map(box => Number(box.value));
      runGreedyPlannerBtn.disabled = true;
      runGreedyPlannerBtn.textContent = "Calculating...";

      try {
        const response = await fetch("/api/greedy-planner", {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: JSON.stringify({ budget, book_ids })
        });
        const data = await response.json();
        if (!response.ok) throw new Error(data.error || "Could not generate purchase plan.");

        document.getElementById("plannerSummary").innerHTML = `
          <p><strong>Available Budget:</strong> ₹${data.budget.toFixed(2)}</p>
          <p><strong>Total Purchase Cost:</strong> ₹${data.total_cost.toFixed(2)}</p>
          <p><strong>Remaining Budget:</strong> ₹${data.remaining_budget.toFixed(2)}</p>
          <p><strong>Selected:</strong> ${data.selected_count} / ${data.total_books}</p>
        `;

        function renderPlannerResultBooks(list) {
          if (!list.length) return "<p>None</p>";
          return `
            <div class="table-card"><table>
              <thead><tr><th>Book ID</th><th>Title</th><th>Purchase Price</th><th>Borrowed (6 months)</th><th>Priority</th><th>Priority / Price</th></tr></thead>
              <tbody>${list.map(book => `
                <tr>
                  <td>#${escapeHtml(book.book_id)}</td>
                  <td>${escapeHtml(book.title)}</td>
                  <td>₹${Number(book.cost).toFixed(2)}</td>
                  <td>${book.borrowing_count}</td>
                  <td>${book.priority}</td>
                  <td>${Number(book.ratio).toFixed(4)}</td>
                </tr>`).join("")}
              </tbody>
            </table></div>`;
        }

        document.getElementById("plannerSelectedBooks").innerHTML = renderPlannerResultBooks(data.selected_books);
        document.getElementById("plannerSkippedBooks").innerHTML = renderPlannerResultBooks(data.skipped_books);
        document.getElementById("plannerNote").textContent = data.note;
        results.style.display = "block";
      } catch (error) {
        errorMsg.textContent = error.message;
        errorMsg.style.display = "block";
      } finally {
        runGreedyPlannerBtn.disabled = false;
        runGreedyPlannerBtn.textContent = "Generate Purchase Plan";
      }
    });
  }

});
