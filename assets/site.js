const search = document.querySelector(".md-search")
const query = search.querySelector(".md-search__input")
search.setAttribute("aria-label", "Search documentation")
for (const toggle of document.querySelectorAll("button[data-toggle]")) {
  toggle.addEventListener("click", () => {
    document.getElementById(toggle.dataset.toggle).click()
    if (toggle.dataset.toggle === "__search") query.focus()
  })
}

search.addEventListener("click", event => {
  if (!event.target.matches(".md-search__overlay, .md-search__scrollwrap, .md-search__output")) return
  const toggle = document.getElementById("__search")
  if (!toggle.checked) return
  event.preventDefault()
  event.stopPropagation()
  if (search.contains(document.activeElement)) document.activeElement.blur()
  toggle.click()
}, true)

const drawer = document.querySelector("#__drawer")
drawer.addEventListener("change", () => {
  const target = drawer.checked ? ".manual" : "header"
  document.querySelector(target + ' [data-toggle="__drawer"]').focus()
})

document$.subscribe(() => {
  for (const actions of document.querySelectorAll(".md-code__nav")) {
    actions.setAttribute("role", "presentation")
  }
})

const backToTop = document.querySelector(".back-to-top")
function updateBackToTop() {
  backToTop.hidden = window.scrollY < window.innerHeight
}
window.addEventListener("scroll", updateBackToTop, { passive: true })
window.addEventListener("resize", updateBackToTop)
updateBackToTop()

const reducedMotion = window.matchMedia("(prefers-reduced-motion: reduce)")
backToTop.addEventListener("click", () => {
  document.querySelector(".wordmark").focus({ preventScroll: true })
  window.scrollTo({ top: 0, behavior: reducedMotion.matches ? "instant" : "smooth" })
  updateBackToTop()
})
