import { initTheme } from "./theme.js";

initTheme();

const sectionTabsEl = document.getElementById("section-tabs");
const sidebarEl = document.getElementById("site-sidebar");
const breadcrumbEl = document.getElementById("doc-breadcrumb");
const copyDocPathBtn = document.getElementById("copy-doc-path");
const docPathTextEl = document.getElementById("doc-path-text");
const docEl = document.getElementById("doc");
const tocEl = document.getElementById("toc-items");
const pagerEl = document.getElementById("doc-pager");
const searchInput = document.getElementById("search-input");
const searchResultsEl = document.getElementById("search-results");
const menuToggle = document.getElementById("menu-toggle");
const backdropEl = document.getElementById("sidebar-backdrop");

let sections = [];
let allDocs = [];
let docToSection = new Map();
let searchIndex = null;
let tocObserver = null;
let currentSectionId = "";
let currentDocPath = "";

function escapeHtml(str) {
  return String(str)
    .replaceAll("&", "&amp;")
    .replaceAll("<", "&lt;")
    .replaceAll(">", "&gt;")
    .replaceAll('"', "&quot;");
}

function slugify(text, used) {
  const base =
    text
      .trim()
      .toLowerCase()
      .replace(/[^\p{L}\p{N}\s-]/gu, "")
      .replace(/\s+/g, "-") || "section";
  let slug = base;
  let i = 2;
  while (used.has(slug)) {
    slug = `${base}-${i++}`;
  }
  used.add(slug);
  return slug;
}

function flattenItems(items, section) {
  const result = [];
  for (const item of items) {
    if (item.path) {
      result.push({ title: item.title, path: item.path, sectionId: section.id, sectionTitle: section.title });
    }
    if (Array.isArray(item.children)) {
      result.push(...flattenItems(item.children, section));
    }
  }
  return result;
}

function getSectionById(id) {
  return sections.find((s) => s.id === id) || sections[0];
}

function getSectionDocs(section) {
  return section.groups.flatMap((g) => flattenItems(g.items, section));
}

function resolveRouteFromUrl() {
  const params = new URLSearchParams(window.location.search);
  const docParam = params.get("doc");
  const secParam = params.get("section");

  if (docParam) {
    const inferredSectionId = docToSection.get(docParam) || secParam || sections[0].id;
    return { sectionId: inferredSectionId, docPath: docParam };
  }

  const sec = getSectionById(secParam);
  return { sectionId: sec.id, docPath: sec.defaultDoc };
}

function buildDocUrl(sectionId, docPath) {
  return `docs.html?section=${encodeURIComponent(sectionId)}&doc=${encodeURIComponent(docPath)}`;
}

function closeMobileSidebar() {
  sidebarEl.classList.remove("open");
  backdropEl.classList.add("hidden");
}

function openMobileSidebar() {
  sidebarEl.classList.add("open");
  backdropEl.classList.remove("hidden");
}

function renderSectionTabs(activeSectionId) {
  if (!sectionTabsEl) return;
  sectionTabsEl.innerHTML = sections
    .map((sec) => {
      const active = sec.id === activeSectionId ? " active" : "";
      return `<a class="section-tab${active}" href="${buildDocUrl(
        sec.id,
        sec.defaultDoc
      )}" data-section="${escapeHtml(sec.id)}">${escapeHtml(sec.title)}</a>`;
    })
    .join("");

  sectionTabsEl.querySelectorAll("a[data-section]").forEach((a) => {
    a.addEventListener("click", (e) => {
      if (e.metaKey || e.ctrlKey || e.shiftKey) return;
      e.preventDefault();
      const sec = getSectionById(a.dataset.section);
      navigateTo(sec.id, sec.defaultDoc);
    });
  });
}

function containsActivePath(item, activePath) {
  if (item.path === activePath) return true;
  if (Array.isArray(item.children)) {
    return item.children.some((child) => containsActivePath(child, activePath));
  }
  return false;
}

function renderSidebarItems(items, sectionId, activePath) {
  return items
    .map((item) => {
      if (Array.isArray(item.children) && item.children.length > 0) {
        const hasActive = containsActivePath(item, activePath);
        const openClass = hasActive ? " open has-active" : "";
        const bookClass = item.isBook ? " is-book" : "";
        return `
          <li class="sidebar-folder${bookClass}${openClass}">
            <button type="button" class="sidebar-folder-btn" title="${escapeHtml(item.title)}" aria-expanded="${
          hasActive ? "true" : "false"
        }">
              <span class="sidebar-caret" aria-hidden="true">▸</span>
              <span>${escapeHtml(item.title)}</span>
            </button>
            <ul class="sidebar-children">
              ${renderSidebarItems(item.children, sectionId, activePath)}
            </ul>
          </li>
        `;
      }

      const active = item.path === activePath ? " active" : "";
      return `
        <li>
          <a class="sidebar-link${active}" title="${escapeHtml(item.title)}" href="${buildDocUrl(
            sectionId,
            item.path
          )}" data-section="${escapeHtml(sectionId)}" data-doc="${escapeHtml(item.path)}">${escapeHtml(
        item.title
      )}</a>
        </li>
      `;
    })
    .join("");
}

function findBreadcrumbTrail(items, targetPath) {
  for (const item of items) {
    if (item.path === targetPath) {
      return [item.title];
    }
    if (Array.isArray(item.children)) {
      const sub = findBreadcrumbTrail(item.children, targetPath);
      if (sub) return [item.title, ...sub];
    }
  }
  return null;
}

function renderBreadcrumb(section, activePath) {
  if (!breadcrumbEl) return;
  let trail = null;
  for (const group of section.groups) {
    trail = findBreadcrumbTrail(group.items, activePath);
    if (trail) break;
  }
  const parts = [section.title, ...(trail || [])];
  breadcrumbEl.innerHTML = parts
    .map((label, idx) => {
      const isLast = idx === parts.length - 1;
      const itemHtml = isLast
        ? `<span class="doc-breadcrumb-current">${escapeHtml(label)}</span>`
        : `<span>${escapeHtml(label)}</span>`;
      return idx === 0 ? itemHtml : `<span class="doc-breadcrumb-sep">/</span>${itemHtml}`;
    })
    .join("");
}

function renderSidebar(section, activePath) {
  const mobileSectionBar = `
    <div class="sidebar-mobile-sections">
      ${sections
        .map((sec) => {
          const active = sec.id === section.id ? " active" : "";
          return `<a class="section-tab${active}" href="${buildDocUrl(
            sec.id,
            sec.defaultDoc
          )}" data-mobile-section="${escapeHtml(sec.id)}">${escapeHtml(sec.title)}</a>`;
        })
        .join("")}
    </div>
  `;

  sidebarEl.innerHTML =
    mobileSectionBar +
    section.groups
      .map(
        (group) => `
        <div class="sidebar-group">
          <div class="sidebar-group-title">${escapeHtml(group.title)}</div>
          <ul class="sidebar-list">
            ${renderSidebarItems(group.items, section.id, activePath)}
          </ul>
        </div>
      `
      )
      .join("");

  sidebarEl.querySelectorAll(".sidebar-folder-btn").forEach((btn) => {
    btn.addEventListener("click", () => {
      const folder = btn.closest(".sidebar-folder");
      const willOpen = !folder.classList.contains("open");
      if (willOpen && folder.classList.contains("is-book")) {
        const parentList = folder.parentElement;
        parentList?.querySelectorAll(":scope > .sidebar-folder.is-book.open").forEach((sibling) => {
          if (sibling !== folder) {
            sibling.classList.remove("open");
            sibling.querySelector(":scope > .sidebar-folder-btn")?.setAttribute("aria-expanded", "false");
          }
        });
      }
      folder.classList.toggle("open", willOpen);
      btn.setAttribute("aria-expanded", willOpen ? "true" : "false");
    });
  });

  sidebarEl.querySelectorAll("a[data-doc]").forEach((link) => {
    link.addEventListener("click", (e) => {
      if (e.metaKey || e.ctrlKey || e.shiftKey) return;
      e.preventDefault();
      navigateTo(link.dataset.section, link.dataset.doc);
      closeMobileSidebar();
    });
  });

  sidebarEl.querySelectorAll("a[data-mobile-section]").forEach((link) => {
    link.addEventListener("click", (e) => {
      if (e.metaKey || e.ctrlKey || e.shiftKey) return;
      e.preventDefault();
      const sec = getSectionById(link.dataset.mobileSection);
      navigateTo(sec.id, sec.defaultDoc);
    });
  });

  const activeLink = sidebarEl.querySelector(".sidebar-link.active");
  if (activeLink) {
    activeLink.scrollIntoView({ block: "nearest" });
  }
}

function renderPager(section, activePath) {
  const docs = getSectionDocs(section);
  const idx = docs.findIndex((d) => d.path === activePath);
  if (idx === -1) {
    pagerEl.innerHTML = "";
    return;
  }
  const prev = docs[idx - 1];
  const next = docs[idx + 1];
  const parts = [];

  if (prev) {
    parts.push(`
      <a class="pager-card prev" href="${buildDocUrl(section.id, prev.path)}" data-section="${escapeHtml(
      section.id
    )}" data-doc="${escapeHtml(prev.path)}">
        <span class="pager-label">← 上一篇</span>
        <span class="pager-title">${escapeHtml(prev.title)}</span>
      </a>
    `);
  }
  if (next) {
    parts.push(`
      <a class="pager-card next" href="${buildDocUrl(section.id, next.path)}" data-section="${escapeHtml(
      section.id
    )}" data-doc="${escapeHtml(next.path)}">
        <span class="pager-label">下一篇 →</span>
        <span class="pager-title">${escapeHtml(next.title)}</span>
      </a>
    `);
  }

  pagerEl.innerHTML = parts.join("");
  pagerEl.querySelectorAll("a[data-doc]").forEach((link) => {
    link.addEventListener("click", (e) => {
      if (e.metaKey || e.ctrlKey || e.shiftKey) return;
      e.preventDefault();
      navigateTo(link.dataset.section, link.dataset.doc);
    });
  });
}

function buildToc() {
  if (tocObserver) {
    tocObserver.disconnect();
    tocObserver = null;
  }

  const headings = [...docEl.querySelectorAll("h2, h3")];
  if (!headings.length) {
    tocEl.innerHTML = `<div class="toc-empty">本页暂无二级目录</div>`;
    return;
  }

  const used = new Set();
  const items = headings.map((h) => {
    const id = h.id || slugify(h.textContent, used);
    h.id = id;
    return { id, text: h.textContent.trim(), level: h.tagName === "H3" ? 3 : 2 };
  });

  tocEl.innerHTML = items
    .map(
      (item) =>
        `<a class="toc-link level-${item.level}" href="#${encodeURIComponent(
          item.id
        )}" data-target="${escapeHtml(item.id)}">${escapeHtml(item.text)}</a>`
    )
    .join("");

  const linkMap = new Map();
  tocEl.querySelectorAll(".toc-link").forEach((a) => linkMap.set(a.dataset.target, a));

  tocObserver = new IntersectionObserver(
    (entries) => {
      for (const entry of entries) {
        if (entry.isIntersecting) {
          linkMap.forEach((a) => a.classList.remove("active"));
          const activeLink = linkMap.get(entry.target.id);
          if (activeLink) activeLink.classList.add("active");
          break;
        }
      }
    },
    { rootMargin: "-72px 0px -70% 0px", threshold: 0.1 }
  );

  headings.forEach((h) => tocObserver.observe(h));
}

function enhanceCodeBlocks() {
  docEl.querySelectorAll("pre code").forEach((codeEl) => {
    if (window.hljs) {
      window.hljs.highlightElement(codeEl);
    }
    const pre = codeEl.parentElement;
    if (!pre || pre.querySelector(".code-copy-btn")) return;

    const btn = document.createElement("button");
    btn.type = "button";
    btn.className = "code-copy-btn";
    btn.textContent = "复制";
    btn.addEventListener("click", async () => {
      try {
        await navigator.clipboard.writeText(codeEl.textContent || "");
        btn.textContent = "已复制";
        setTimeout(() => (btn.textContent = "复制"), 1500);
      } catch {
        btn.textContent = "失败";
        setTimeout(() => (btn.textContent = "复制"), 1500);
      }
    });
    pre.appendChild(btn);
  });
}

function renderMath() {
  if (typeof window.renderMathInElement === "function") {
    window.renderMathInElement(docEl, {
      delimiters: [
        { left: "$$", right: "$$", display: true },
        { left: "$", right: "$", display: false },
        { left: "\\[", right: "\\]", display: true },
        { left: "\\(", right: "\\)", display: false }
      ],
      throwOnError: false
    });
  }
}

function bindInternalLinksAndImages(activePath) {
  const baseDir = activePath.includes("/") ? activePath.slice(0, activePath.lastIndexOf("/") + 1) : "";

  docEl.querySelectorAll("img[src]").forEach((img) => {
    const src = img.getAttribute("src");
    if (!src || /^https?:\/\//i.test(src) || src.startsWith("/") || src.startsWith("data:")) return;
    const resolved = new URL(src, `https://local/${baseDir}`).pathname.replace(/^\/+/, "");
    img.setAttribute("src", `docs/${resolved}`);
  });

  docEl.querySelectorAll("a[href]").forEach((a) => {
    const href = a.getAttribute("href");
    if (!href || href.startsWith("#") || /^https?:\/\//i.test(href) || href.startsWith("mailto:")) {
      return;
    }

    const [rawPath, hash] = href.split("#");
    if (rawPath.toLowerCase().endsWith(".md")) {
      const resolved = decodeURIComponent(
        new URL(rawPath, `https://local/${baseDir}`).pathname.replace(/^\/+/, "")
      );
      const targetSec = docToSection.get(resolved) || currentSectionId;
      a.setAttribute("href", buildDocUrl(targetSec, resolved) + (hash ? `#${hash}` : ""));
      a.addEventListener("click", (e) => {
        if (e.metaKey || e.ctrlKey || e.shiftKey) return;
        e.preventDefault();
        navigateTo(targetSec, resolved);
      });
    } else if (/\.(c|h|cpp|hpp)$/i.test(rawPath)) {
      const resolved = decodeURIComponent(
        new URL(rawPath, `https://local/${baseDir}`).pathname.replace(/^\/+/, "")
      );
      a.setAttribute("href", `docs/${resolved}`);
      a.setAttribute("target", "_blank");
      a.setAttribute("rel", "noopener");
    }
  });
}

async function loadDoc(sectionId, docPath, pushState = false) {
  const section = getSectionById(sectionId);
  currentSectionId = section.id;
  currentDocPath = docPath;

  if (pushState) {
    history.pushState({ sectionId: section.id, docPath }, "", buildDocUrl(section.id, docPath));
  }

  renderSectionTabs(section.id);
  renderSidebar(section, docPath);
  renderBreadcrumb(section, docPath);
  if (docPathTextEl) {
    docPathTextEl.textContent = `docs/${docPath}`;
  }
  renderPager(section, docPath);
  docEl.innerHTML = `<div class="loading">正在加载文档…</div>`;

  try {
    const res = await fetch(`docs/${docPath}`);
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    const markdown = await res.text();

    if (window.marked) {
      window.marked.setOptions({ gfm: true, breaks: false });
      docEl.innerHTML = window.marked.parse(markdown);
    } else {
      docEl.innerHTML = `<pre>${escapeHtml(markdown)}</pre>`;
    }

    const firstHeading = docEl.querySelector("h1");
    document.title = firstHeading ? `${firstHeading.textContent} · ElianNotes` : "ElianNotes · 文档";

    enhanceCodeBlocks();
    renderMath();
    bindInternalLinksAndImages(docPath);
    buildToc();
    window.scrollTo({ top: 0, behavior: "instant" });
  } catch (err) {
    docEl.innerHTML = `
      <h1>无法加载文档</h1>
      <p>路径：<code>docs/${escapeHtml(docPath)}</code>（${escapeHtml(String(err.message || err))}）</p>
      <p>如果你是直接双击打开 HTML 文件（<code>file://</code>），请改用本地静态服务器预览（如 <code>python -m http.server 8000</code>）。</p>
    `;
    tocEl.innerHTML = "";
  }
}

function navigateTo(sectionId, docPath) {
  if (sectionId === currentSectionId && docPath === currentDocPath) return;
  loadDoc(sectionId, docPath, true);
}

async function ensureSearchIndex() {
  if (searchIndex) return searchIndex;
  const entries = await Promise.all(
    allDocs.map(async (item) => {
      try {
        const res = await fetch(`docs/${item.path}`);
        const text = res.ok ? await res.text() : "";
        return { ...item, content: text };
      } catch {
        return { ...item, content: "" };
      }
    })
  );
  searchIndex = entries;
  return searchIndex;
}

function initSearch() {
  let timer = null;

  searchInput.addEventListener("input", () => {
    clearTimeout(timer);
    const q = searchInput.value.trim().toLowerCase();
    if (!q) {
      searchResultsEl.classList.add("hidden");
      searchResultsEl.innerHTML = "";
      return;
    }

    timer = setTimeout(async () => {
      const index = await ensureSearchIndex();
      const matches = [];

      for (const item of index) {
        const titleHit = item.title.toLowerCase().includes(q);
        const pos = item.content.toLowerCase().indexOf(q);
        if (titleHit || pos !== -1) {
          let snippet = "";
          if (pos !== -1) {
            const start = Math.max(0, pos - 24);
            const end = Math.min(item.content.length, pos + q.length + 52);
            snippet = item.content.slice(start, end).replace(/\s+/g, " ");
          }
          matches.push({ item, snippet, score: titleHit ? 2 : 1 });
        }
      }

      matches.sort((a, b) => b.score - a.score);

      if (!matches.length) {
        searchResultsEl.innerHTML = `<div class="search-empty">没有找到包含 “${escapeHtml(q)}” 的笔记</div>`;
      } else {
        searchResultsEl.innerHTML = matches
          .slice(0, 10)
          .map(
            ({ item, snippet }) => `
            <a class="search-item" href="${buildDocUrl(item.sectionId, item.path)}" data-section="${escapeHtml(
              item.sectionId
            )}" data-doc="${escapeHtml(item.path)}">
              <div class="search-item-title">
                <span>${escapeHtml(item.title)}</span>
                <span class="search-item-badge">${escapeHtml(item.sectionTitle)}</span>
              </div>
              ${snippet ? `<div class="search-item-snippet">${escapeHtml(snippet)}</div>` : ""}
            </a>
          `
          )
          .join("");

        searchResultsEl.querySelectorAll("a[data-doc]").forEach((a) => {
          a.addEventListener("click", (e) => {
            e.preventDefault();
            searchResultsEl.classList.add("hidden");
            searchInput.value = "";
            navigateTo(a.dataset.section, a.dataset.doc);
          });
        });
      }

      searchResultsEl.classList.remove("hidden");
    }, 150);
  });

  document.addEventListener("click", (e) => {
    if (!e.target.closest(".search-box")) {
      searchResultsEl.classList.add("hidden");
    }
  });

  document.addEventListener("keydown", (e) => {
    if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === "k") {
      e.preventDefault();
      searchInput.focus();
      searchInput.select();
    } else if (e.key === "Escape") {
      searchResultsEl.classList.add("hidden");
    }
  });
}

async function init() {
  menuToggle?.addEventListener("click", () => {
    if (sidebarEl.classList.contains("open")) closeMobileSidebar();
    else openMobileSidebar();
  });
  backdropEl?.addEventListener("click", closeMobileSidebar);

  copyDocPathBtn?.addEventListener("click", async () => {
    if (!currentDocPath || !docPathTextEl) return;
    const text = `docs/${currentDocPath}`;
    try {
      await navigator.clipboard.writeText(text);
      docPathTextEl.textContent = "已复制路径 ✓";
      setTimeout(() => (docPathTextEl.textContent = `docs/${currentDocPath}`), 1400);
    } catch {
      docPathTextEl.textContent = text;
    }
  });

  try {
    const res = await fetch("docs/sections.json");
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    sections = await res.json();
    allDocs = sections.flatMap((sec) => getSectionDocs(sec));
    docToSection = new Map(allDocs.map((d) => [d.path, d.sectionId]));
  } catch (err) {
    sidebarEl.innerHTML = `<div class="sidebar-loading">目录加载失败：${escapeHtml(String(err.message || err))}</div>`;
    return;
  }

  initSearch();
  window.addEventListener("popstate", () => {
    const route = resolveRouteFromUrl();
    loadDoc(route.sectionId, route.docPath, false);
  });

  const initial = resolveRouteFromUrl();
  await loadDoc(initial.sectionId, initial.docPath, false);
}

init();
