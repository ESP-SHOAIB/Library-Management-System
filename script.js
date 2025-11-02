const BASE = "http://127.0.0.1:18080";
function showMessage(text, type = "info") 
{
  let el = document.getElementById("messageBox");
  if (!el) 
  {
    el = document.createElement("div");
    el.id = "messageBox";
    el.style.margin = "18px auto";
    el.style.width = "80%";
    el.style.textAlign = "center";
    document.querySelector(".main-content").prepend(el);
  }
  el.innerHTML = text;
  el.style.color = type === "error" ? "#c62828" : (type === "success" ? "#2e7d32" : "#333");
}

function toggleSidebar() 
  {
    document.getElementById("sidebar").classList.toggle("active");
  }

function toArrayMaybe(objOrArray) 
{
  if (!objOrArray) return [];
  if (Array.isArray(objOrArray)) return objOrArray;
  if (typeof objOrArray === "object") 
  {
    const values = Object.values(objOrArray);
    if (values.length && values.every(v => typeof v === "object")) return values;
  }
  return [];
}

function renderBooksFromData(data) 
{
  console.log("raw data from server:", data);
  const booksRoot = data && (data.books ?? data);
  const books = toArrayMaybe(booksRoot);
  const tableBody = document.getElementById("tableBody");
  const resultsTable = document.getElementById("resultsTable");
  if (!tableBody || !resultsTable) 
  {
    console.warn("Missing table elements in DOM");
    return;
  }

  tableBody.innerHTML = "";
  if (!books.length) 
  {
    resultsTable.style.display = "none";
    showMessage("No books found.", "info");
    return;
  }

  books.forEach(book => 
  {
    const tr = document.createElement("tr");

    const isbn = book.isbn ?? book.ISBN ?? "";
    const title = book.title ?? book.TITLE ?? "";
    const author = book.author ?? book.AUTHOR ?? "";
    const genres = book.genres ?? book.GENRES ?? "";
    const copies = (book.copies ?? book.COPIES ?? 0);

    tr.innerHTML = `
      <td>${isbn}</td>
      <td>${title}</td>
      <td>${author}</td>
      <td>${genres}</td>
      <td>${copies}</td>
      <td>
        <button class="issue-btn" ${copies<=0 ? "disabled" : ""} data-isbn="${isbn}">Issue</button>
        <button class="return-btn" data-isbn="${isbn}">Return</button>
      </td>
    `;
    tableBody.appendChild(tr);
  });

  tableBody.querySelectorAll(".issue-btn").forEach(b => 
  {
    b.addEventListener("click", () => 
    {
      const isbn = b.dataset.isbn;
      issueBookPrompt(isbn);
    });
  });
  tableBody.querySelectorAll(".return-btn").forEach(b => 
  {
    b.addEventListener("click", () => 
    {
      const isbn = b.dataset.isbn;
      returnBookPrompt(isbn);
    });
  });

  resultsTable.style.display = "block";
  showMessage(`${books.length} book(s) found.`, "success");
}

async function searchBooks(event) 
{
  if (event) event.preventDefault();
  const qEl = document.getElementById("searchInput");
  if (!qEl) return;
  const q = qEl.value.trim();
  if (!q) 
  {
    showMessage("Please enter search text.", "error");
    return;
  }

  showMessage("Searching...", "info");
  try 
  {
    const resp = await fetch(`${BASE}/searchBook?q=${encodeURIComponent(q)}`, { method: "GET" });
    if (!resp.ok) throw new Error(`Server returned ${resp.status}`);
    const data = await resp.json();
    renderBooksFromData(data);
  } catch (err) 
  {
    console.error("Fetch error:", err);
    showMessage("❌ Fetch request failed. Check server connection.", "error");
    const resultsTable = document.getElementById("resultsTable");
    if (resultsTable) resultsTable.style.display = "none";
  }
}

function issueBookPrompt(isbn) 
{
  const student = prompt("Enter Student UID to issue to:");
  if (!student) return;
  issueBook(isbn, student);
}

async function issueBook(isbn, student) 
{
  try 
  {
    const resp = await fetch(`${BASE}/issueBook`, 
    {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify
      ({ 
        isbn, 
        student, 
        copies: 1 
      })
    });

    const data = await resp.json();
    if (!resp.ok) throw new Error(data.message || `HTTP ${resp.status}`);

    alert(`✅ ${data.message}${data.issued_copies ? ` (${data.issued_copies} copy)` : ""}`);

    const q = document.getElementById("searchInput")?.value || "";
    if (q) searchBooks();
  } catch (err) 
  {
    console.error(err);
    alert("Error issuing book: " + (err.message || err));
  }
}

function returnBookPrompt(isbn) 
{
  const student = prompt("Enter Student UID returning book:");
  if (!student) return;
  returnBook(isbn, student);
}

async function returnBook(isbn, student) 
{
  try 
  {
    const resp = await fetch(`${BASE}/returnBook`, 
    {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify
      ({ 
        isbn, 
        student, 
        copies: 1  
      })
    });

    const data = await resp.json();
    if (!resp.ok) throw new Error(data.message || `HTTP ${resp.status}`);
    alert(`✅ ${data.message}${data.returned_copies ? ` (${data.returned_copies} copy)` : ""}`);

    const q = document.getElementById("searchInput")?.value || "";
    if (q) searchBooks();
  } catch (err) 
  {
    console.error(err);
    alert("Error returning book: " + (err.message || err));
  }
}

async function loadInventory() 
{
  try 
  {
    const resp = await fetch(`${BASE}/allBooks`);
    if (!resp.ok) throw new Error(`HTTP ${resp.status}`);
    const data = await resp.json();
    const rows = toArrayMaybe(data.books ?? data);
    const inventoryTableBody = document.getElementById("inventoryTableBody");
    if (!inventoryTableBody) return;
    inventoryTableBody.innerHTML = "";
    rows.forEach(r => 
    {
      const isbn = r.isbn ?? r.ISBN ?? "";
      const title = r.title ?? r.TITLE ?? "";
      const genres = r.genres ?? r.GENRES ?? "";
      const copies = r.copies ?? r.COPIES ?? 0;
      const tr = document.createElement("tr");
      tr.innerHTML = `<td>${isbn}</td><td>${title}</td><td>${genres}</td><td>${copies}</td>`;
      inventoryTableBody.appendChild(tr);
    });
  } catch (err) 
  {
    console.error(err);
    showMessage("Unable to load inventory.", "error");
  }
}

async function loadLogs() 
{
  try 
  {
    const resp = await fetch(`${BASE}/transactionLogs`);
    if (!resp.ok) throw new Error(`HTTP ${resp.status}`);

    const data = await resp.json();
    const rows = toArrayMaybe(data.logs ?? data);

    const logsTableBody = document.getElementById("logsTableBody");
    if (!logsTableBody) return;
    logsTableBody.innerHTML = "";

    rows.forEach(r => 
    {
      const tr = document.createElement("tr");

      const txnId = r.txn_id ?? r.TXN_ID ?? "";
      const user = r.student ?? r.USER_ID ?? r.USER_UID ?? "";
      const book = r.isbn ?? r.BOOK_ID ?? "";
      const action = r.action ?? r.ACTIONS ?? "";
      const date = r.date ?? r.TIMESTAMP ?? "";
      const copies = r.copies ?? r.COPIES ?? 1;

      const statusClass = action.toLowerCase() === "issue" ? "issued" : "returned";

      tr.innerHTML = `
        <td>${txnId}</td>
        <td>${user}</td>
        <td>${book}</td>
        <td><span class="status ${statusClass}">${action}</span></td>
        <td>${date}</td>
        <td>${copies}</td>
      `;
      logsTableBody.appendChild(tr);
    });
  } catch (err) 
  {
    console.error(err);
    showMessage("Unable to load transaction logs.", "error");
  }
}

async function addBookSubmit(ev) 
{
  ev.preventDefault();
  const f = ev.target;
  const isbn = f.querySelector('[name="isbn"]').value.trim();
  const title = f.querySelector('[name="title"]').value.trim();
  const author = f.querySelector('[name="author"]').value.trim();
  const genres = f.querySelector('[name="genres"]').value.trim();
  const copies = parseInt(f.querySelector('[name="copies"]').value, 10) || 0;

  try 
  {
    const resp = await fetch(`${BASE}/addBook`, 
    {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ isbn, title, author, genres, copies })
    });
    const text = await resp.text();
    if (!resp.ok) throw new Error(text || `HTTP ${resp.status}`);
    alert(text);
    f.reset();
  } catch (err) 
  {
    console.error(err);
    alert("Unable to add book: " + (err.message || err));
  }
}

document.addEventListener("DOMContentLoaded", () => 
  {
  const issueForm = document.getElementById("issueForm");

  if (issueForm) 
    {
      issueForm.addEventListener("submit", async (ev) => 
        {
          ev.preventDefault();

          const student = issueForm.querySelector('[name="uid"]').value.trim();
          const isbn = issueForm.querySelector('[name="book_id"]').value.trim();
          const copies = parseInt(issueForm.querySelector('[name="copies"]').value.trim(), 10) || 0;

          if (!student || !isbn || copies <= 0) 
            {
              alert("⚠️ Please fill all fields correctly before submitting.");
              return;
            }

      try 
      {
        const resp = await fetch(`${BASE}/issueBook`, 
        {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: JSON.stringify({ student, isbn, copies }),
        });

        const rawText = await resp.text(); 
        let message = rawText;

        try 
        {
          const data = JSON.parse(rawText); 
          message = data.message || rawText;
        } catch {}

        if (!resp.ok) throw new Error(message);

        alert("✅ " + message);
        issueForm.reset();
      } catch (err) 
      {
        console.error(err);
        alert("❌ Unable to issue book: " + (err.message || err));
      }
    });
  }
});

document.addEventListener("DOMContentLoaded", () => 
  {
    const returnForm = document.getElementById("returnForm");

    if (returnForm) 
      {
        returnForm.addEventListener("submit", async (ev) => {
        ev.preventDefault();

        const student = returnForm.querySelector('[name="uid"]').value.trim();
        const isbn = returnForm.querySelector('[name="book_id"]').value.trim();
        const copies = parseInt(returnForm.querySelector('[name="copies"]').value.trim(), 10) || 0;

        if (!student || !isbn || copies <= 0) 
          {
            alert("⚠️ Please fill all fields correctly before submitting.");
            return;
          }

      try 
      {
        const resp = await fetch(`${BASE}/returnBook`, 
        {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: JSON.stringify({ student, isbn, copies }),
        });

        const data = await resp.json();
        if (!resp.ok) throw new Error(data.message || `HTTP ${resp.status}`);

        alert("✅ " + data.message);
        returnForm.reset();
      } catch (err) 
      {
        console.error(err);
        alert("❌ Unable to return book: " + (err.message || err));
      }
    });
  }
});

document.addEventListener("click", function (event) 
{
  const sidebar = document.getElementById("sidebar");
  const menuIcon = document.querySelector(".menu-icon");
  if (sidebar.classList.contains("active") &&
      !sidebar.contains(event.target) &&
      !menuIcon.contains(event.target)) 
       {
         sidebar.classList.remove("active");
      }
});

document.addEventListener("DOMContentLoaded", () => 
{
  const searchForm = document.getElementById("searchForm");
  if (searchForm) searchForm.addEventListener("submit", searchBooks);

  if (document.getElementById("inventoryTableBody")) loadInventory();

  if (document.getElementById("logsTableBody")) loadLogs();

  const addBookForm = document.getElementById("addBookForm");
  if (addBookForm) addBookForm.addEventListener("submit", addBookSubmit);

  const searchInput = document.getElementById("searchInput");
  if (searchInput) searchInput.focus();
});