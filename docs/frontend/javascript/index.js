import "@fontsource/barlow/latin-400.css"
import "@fontsource/barlow/latin-600.css"
import "@fontsource/barlow/latin-800.css"
import "@fontsource-variable/fira-code"
import "$styles/index.css"
import "$styles/board.css"
import "$styles/syntax-highlighting.css"

const root = document.documentElement
const save = (key, value) => {
  try {
    localStorage.setItem(key, value)
  } catch {
    // storage is off: the choice lasts as long as the page
  }
}

// The theme and the board: the reader's choices, kept in localStorage (the
// <head> applies them before the first paint).
document.querySelector(".theme-toggle").addEventListener("click", () => {
  const theme = root.dataset.theme === "dark" ? "light" : "dark"
  root.dataset.theme = root.dataset.pfTheme = theme
  save("theme", theme)
})

const choices = document.querySelectorAll("[data-board-choice]")
const showBoard = (board) => {
  root.dataset.board = board
  choices.forEach((button) => button.setAttribute("aria-pressed", String(button.dataset.boardChoice === board)))
}
showBoard(root.dataset.board)
choices.forEach((button) =>
  button.addEventListener("click", () => {
    showBoard(button.dataset.boardChoice)
    save("board", button.dataset.boardChoice)
  }),
)

// The sidebar, a drawer on narrow screens.
const menu = document.querySelector(".menu-toggle")
const openMenu = (open) => {
  root.classList.toggle("sidebar-open", open)
  menu.setAttribute("aria-expanded", String(open))
}
menu.addEventListener("click", () => openMenu(!root.classList.contains("sidebar-open")))
document.querySelector("main").addEventListener("click", () => openMenu(false))
document.addEventListener("keydown", (event) => {
  if (event.key !== "Escape" || !root.classList.contains("sidebar-open")) return
  openMenu(false)
  menu.focus()
})

// A Copy button on each code block. Text in another board's name is hidden,
// and innerText leaves it out.
const words = root.lang === "ja" ? ["コピー", "コピーしました"] : ["Copy", "Copied"]
document.querySelectorAll("div.highlighter-rouge").forEach((block) => {
  const button = document.createElement("button")
  button.type = "button"
  button.className = "copy"
  button.textContent = words[0]
  button.addEventListener("click", async () => {
    try {
      await navigator.clipboard.writeText(block.querySelector("pre").innerText.trimEnd() + "\n")
    } catch {
      return
    }
    button.textContent = words[1]
    setTimeout(() => (button.textContent = words[0]), 1500)
  })
  block.append(button)
})
