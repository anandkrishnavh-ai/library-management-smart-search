// Check session immediately to prevent visual flicker
if (localStorage.getItem("isLoggedIn") === "true") {
  window.location.replace("index.html");
}

document.addEventListener("DOMContentLoaded", () => {
  const form = document.getElementById("loginForm");
  const usernameInput = document.getElementById("username");
  const passwordInput = document.getElementById("password");
  const alertBox = document.getElementById("alertBox");
  const alertMessage = document.getElementById("alertMessage");

  form.addEventListener("submit", (e) => {
    e.preventDefault();
    alertBox.style.display = "none";

    const username = usernameInput.value.trim();
    const password = passwordInput.value.trim();

    if (username === "admin" && password === "admin123") {
      localStorage.setItem("isLoggedIn", "true");
      window.location.replace("index.html");
    } else {
      alertMessage.textContent = "Invalid username or password. Try admin / admin123";
      alertBox.style.display = "block";
    }
  });
});
