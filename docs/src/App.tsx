import { useCallback, useEffect, useMemo, useState } from 'react';
import { SearchModal } from './components/SearchModal';
import { DOC_PAGES, LEGACY_HASH_MAP, SECTIONS } from './data/site';
import { GuidePages } from './pages/GuidePages';
import { ReferencePages } from './pages/ReferencePages';
import type { PageId, SectionId } from './types';

function parseHash(): { pageId: PageId; anchor?: string } {
  const raw = window.location.hash.replace(/^#/, '');
  if (!raw) return { pageId: 'overview' };

  // Support legacy single-page anchors (#diagnostics, #controls, #cli, etc.)
  if (!raw.startsWith('/')) {
    const mapped = LEGACY_HASH_MAP[raw];
    if (mapped) return mapped;
    return { pageId: 'overview' };
  }

  const [pathPart, queryPart] = raw.split('?');
  const found = DOC_PAGES.find((p) => p.route === pathPart);
  let anchor: string | undefined;
  if (queryPart) {
    const params = new URLSearchParams(queryPart);
    anchor = params.get('h') ?? undefined;
  }
  return { pageId: found ? found.id : 'overview', anchor };
}

function buildHash(pageId: PageId, anchor?: string): string {
  const meta = DOC_PAGES.find((p) => p.id === pageId) ?? DOC_PAGES[0];
  return anchor ? `#${meta.route}?h=${encodeURIComponent(anchor)}` : `#${meta.route}`;
}

export default function App() {
  const initial = useMemo(() => parseHash(), []);
  const [pageId, setPageId] = useState<PageId>(initial.pageId);
  const [pendingAnchor, setPendingAnchor] = useState<string | undefined>(initial.anchor);
  const [activeHeading, setActiveHeading] = useState<string>('');
  const [sidebarOpen, setSidebarOpen] = useState(false);
  const [mobileTocOpen, setMobileTocOpen] = useState(false);
  const [searchOpen, setSearchOpen] = useState(false);
  const [collapsedGroups, setCollapsedGroups] = useState<Record<string, boolean>>({});
  const [theme, setTheme] = useState<'light' | 'dark'>(() => {
    try {
      const saved = window.localStorage.getItem('waml-docs-theme');
      if (saved === 'dark' || saved === 'light') return saved;
    } catch {
      /* ignore */
    }
    return 'light';
  });

  const currentPage = useMemo(() => DOC_PAGES.find((p) => p.id === pageId) ?? DOC_PAGES[0], [pageId]);
  const pageIndex = useMemo(() => DOC_PAGES.findIndex((p) => p.id === currentPage.id), [currentPage.id]);
  const prevPage = pageIndex > 0 ? DOC_PAGES[pageIndex - 1] : null;
  const nextPage = pageIndex < DOC_PAGES.length - 1 ? DOC_PAGES[pageIndex + 1] : null;

  // Apply theme attribute to document root
  useEffect(() => {
    document.documentElement.dataset.theme = theme;
    try {
      window.localStorage.setItem('waml-docs-theme', theme);
    } catch {
      /* ignore */
    }
  }, [theme]);

  // Update document title per page for orientation and browser history
  useEffect(() => {
    document.title =
      currentPage.id === 'overview'
        ? 'Waml v3.0 — Native Win32 Language Documentation'
        : `${currentPage.title} — Waml v3.0 Docs`;
  }, [currentPage]);

  // Sync browser back/forward hash navigation
  useEffect(() => {
    const onHashChange = () => {
      const parsed = parseHash();
      setPageId(parsed.pageId);
      setPendingAnchor(parsed.anchor);
      setSidebarOpen(false);
      setMobileTocOpen(false);
    };
    window.addEventListener('hashchange', onHashChange);
    return () => window.removeEventListener('hashchange', onHashChange);
  }, []);

  // Scroll to anchor or top when page changes
  useEffect(() => {
    if (pendingAnchor) {
      window.setTimeout(() => {
        const el = document.getElementById(pendingAnchor);
        if (el) {
          el.scrollIntoView({ behavior: 'smooth', block: 'start' });
          setActiveHeading(pendingAnchor);
        }
        setPendingAnchor(undefined);
      }, 40);
    } else {
      window.scrollTo({ top: 0, behavior: 'auto' });
      setActiveHeading(currentPage.headings[0]?.id ?? '');
    }
  }, [currentPage, pendingAnchor]);

  // Right TOC scrollspy
  useEffect(() => {
    const els = currentPage.headings
      .map((h) => document.getElementById(h.id))
      .filter(Boolean) as HTMLElement[];
    if (els.length === 0) return;

    const obs = new IntersectionObserver(
      (entries) => {
        const visible = entries.find((e) => e.isIntersecting);
        if (visible) setActiveHeading(visible.target.id);
      },
      { rootMargin: '-15% 0px -70% 0px' },
    );
    els.forEach((el) => obs.observe(el));
    return () => obs.disconnect();
  }, [currentPage]);

  // Global keyboard shortcuts: Ctrl+K / / for search, Escape to close drawers
  useEffect(() => {
    const onKey = (e: KeyboardEvent) => {
      const tag = (document.activeElement as HTMLElement | null)?.tagName ?? '';
      const inInput = tag === 'INPUT' || tag === 'TEXTAREA';
      if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'k') {
        e.preventDefault();
        setSearchOpen((o) => !o);
      } else if (e.key === '/' && !inInput && !searchOpen) {
        e.preventDefault();
        setSearchOpen(true);
      } else if (e.key === 'Escape') {
        setSidebarOpen(false);
        setSearchOpen(false);
      }
    };
    window.addEventListener('keydown', onKey);
    return () => window.removeEventListener('keydown', onKey);
  }, [searchOpen]);

  const navigate = useCallback((nextId: PageId, anchor?: string) => {
    const targetHash = buildHash(nextId, anchor);
    if (window.location.hash !== targetHash) {
      window.location.hash = targetHash;
    } else if (anchor) {
      const el = document.getElementById(anchor);
      if (el) el.scrollIntoView({ behavior: 'smooth', block: 'start' });
    }
    setPageId(nextId);
    setPendingAnchor(anchor);
    setSidebarOpen(false);
    setMobileTocOpen(false);
  }, []);

  const toggleGroup = (sec: SectionId) => {
    setCollapsedGroups((prev) => ({ ...prev, [sec]: !prev[sec] }));
  };

  const isGuidePage =
    currentPage.id === 'overview' ||
    currentPage.id === 'get-started' ||
    currentPage.id === 'architecture' ||
    currentPage.id.startsWith('guide-');

  return (
    <>
      <a className="skip-link" href="#main-content">
        Skip to main content
      </a>

      <header className="site-header">
        <div className="header-inner">
          <div className="header-left">
            <button
              type="button"
              className="icon-btn mobile-only"
              aria-label="Open navigation menu"
              aria-expanded={sidebarOpen}
              onClick={() => setSidebarOpen((o) => !o)}
            >
              Menu
            </button>
            <a
              href={buildHash('overview')}
              className="brand"
              onClick={(e) => {
                e.preventDefault();
                navigate('overview');
              }}
            >
              <span className="brand-mark" aria-hidden="true">
                W
              </span>
              <span className="brand-name">Waml</span>
              <span className="brand-ver">v3.0</span>
            </a>

            <nav className="top-nav" aria-label="Primary documentation sections">
              {SECTIONS.map((sec) => (
                <a
                  key={sec.id}
                  href={buildHash(sec.defaultPage)}
                  className={`top-nav-link ${currentPage.section === sec.id ? 'active' : ''}`}
                  aria-current={currentPage.section === sec.id ? 'true' : undefined}
                  onClick={(e) => {
                    e.preventDefault();
                    navigate(sec.defaultPage);
                  }}
                >
                  {sec.label}
                </a>
              ))}
            </nav>
          </div>

          <div className="header-right">
            <button
              type="button"
              className="search-trigger"
              onClick={() => setSearchOpen(true)}
              aria-label="Search documentation (Ctrl+K or slash)"
            >
              <span className="search-placeholder">Search docs...</span>
              <kbd>Ctrl K</kbd>
            </button>

            <button
              type="button"
              className="icon-btn"
              onClick={() => setTheme((t) => (t === 'light' ? 'dark' : 'light'))}
              aria-label={`Switch to ${theme === 'light' ? 'dark' : 'light'} theme`}
            >
              {theme === 'light' ? 'Dark' : 'Light'}
            </button>

            <a
              className="ext-link"
              href="https://github.com/nadermkhan/waml"
              target="_blank"
              rel="noreferrer"
            >
              GitHub <span aria-hidden="true">↗</span>
            </a>
          </div>
        </div>
      </header>

      <div className="portal-shell">
        {sidebarOpen && (
          <div className="drawer-backdrop" onClick={() => setSidebarOpen(false)} aria-hidden="true" />
        )}

        <aside className={`left-sidebar ${sidebarOpen ? 'open' : ''}`} aria-label="Documentation navigation">
          <div className="sidebar-mobile-head mobile-only">
            <strong>Documentation</strong>
            <button type="button" className="icon-btn" onClick={() => setSidebarOpen(false)}>
              Close
            </button>
          </div>

          <nav>
            {SECTIONS.map((sec) => {
              const items = DOC_PAGES.filter((p) => p.section === sec.id);
              const collapsed = !!collapsedGroups[sec.id];
              return (
                <div key={sec.id} className="sidebar-group">
                  <button
                    type="button"
                    className="sidebar-group-btn"
                    aria-expanded={!collapsed}
                    onClick={() => toggleGroup(sec.id)}
                  >
                    <span>{sec.label}</span>
                    <span className="chevron" aria-hidden="true">
                      {collapsed ? '+' : '−'}
                    </span>
                  </button>
                  {!collapsed && (
                    <ul className="sidebar-list">
                      {items.map((item) => (
                        <li key={item.id}>
                          <a
                            href={buildHash(item.id)}
                            className={`sidebar-link ${currentPage.id === item.id ? 'active' : ''}`}
                            aria-current={currentPage.id === item.id ? 'page' : undefined}
                            onClick={(e) => {
                              e.preventDefault();
                              navigate(item.id);
                            }}
                          >
                            {item.shortTitle}
                          </a>
                        </li>
                      ))}
                    </ul>
                  )}
                </div>
              );
            })}
          </nav>

          <div className="sidebar-foot">
            <a href="./llms.txt">llms.txt</a>
            <a href="./sitemap.xml">sitemap.xml</a>
          </div>
        </aside>

        <main id="main-content" className="article-col">
          <nav className="breadcrumbs" aria-label="Breadcrumb">
            <a
              href={buildHash('overview')}
              onClick={(e) => {
                e.preventDefault();
                navigate('overview');
              }}
            >
              Docs
            </a>
            <span aria-hidden="true">/</span>
            <a
              href={buildHash(SECTIONS.find((s) => s.id === currentPage.section)?.defaultPage ?? 'overview')}
              onClick={(e) => {
                e.preventDefault();
                const def = SECTIONS.find((s) => s.id === currentPage.section)?.defaultPage ?? 'overview';
                navigate(def);
              }}
            >
              {currentPage.sectionLabel}
            </a>
            <span aria-hidden="true">/</span>
            <span aria-current="page">{currentPage.shortTitle}</span>
          </nav>

          {currentPage.id !== 'overview' && (
            <header className="article-header">
              <div className="meta-strip">
                <span>Waml v3.0</span>
                <span>Windows x86-64</span>
                <span>{currentPage.audience}</span>
              </div>
              <h1>{currentPage.title}</h1>
              <p className="lead">{currentPage.summary}</p>
            </header>
          )}

          {currentPage.headings.length > 1 && (
            <div className="mobile-toc">
              <button
                type="button"
                className="mobile-toc-btn"
                aria-expanded={mobileTocOpen}
                onClick={() => setMobileTocOpen((o) => !o)}
              >
                <span>On this page</span>
                <span aria-hidden="true">{mobileTocOpen ? '−' : '+'}</span>
              </button>
              {mobileTocOpen && (
                <ul className="toc-list">
                  {currentPage.headings.map((h) => (
                    <li key={h.id}>
                      <a
                        href={buildHash(currentPage.id, h.id)}
                        className={`toc-link ${activeHeading === h.id ? 'active' : ''}`}
                        onClick={(e) => {
                          e.preventDefault();
                          navigate(currentPage.id, h.id);
                        }}
                      >
                        {h.title}
                      </a>
                    </li>
                  ))}
                </ul>
              )}
            </div>
          )}

          <article className="article-body">
            {isGuidePage ? (
              <GuidePages pageId={currentPage.id} onNavigate={navigate} />
            ) : (
              <ReferencePages pageId={currentPage.id} />
            )}
          </article>

          <nav className="prev-next" aria-label="Page sequence navigation">
            {prevPage ? (
              <a
                href={buildHash(prevPage.id)}
                className="pn-card"
                onClick={(e) => {
                  e.preventDefault();
                  navigate(prevPage.id);
                }}
              >
                <span className="pn-dir">← Previous</span>
                <strong>{prevPage.shortTitle}</strong>
              </a>
            ) : (
              <div />
            )}
            {nextPage ? (
              <a
                href={buildHash(nextPage.id)}
                className="pn-card pn-next"
                onClick={(e) => {
                  e.preventDefault();
                  navigate(nextPage.id);
                }}
              >
                <span className="pn-dir">Next →</span>
                <strong>{nextPage.shortTitle}</strong>
              </a>
            ) : (
              <div />
            )}
          </nav>

          <footer className="site-footer">
            <span>Waml v3.0 · Created by Nader Mahbub Khan</span>
            <div className="footer-links">
              <a href="https://github.com/nadermkhan/waml" target="_blank" rel="noreferrer">
                GitHub ↗
              </a>
              <a href="https://github.com/nadermkhan/waml/issues" target="_blank" rel="noreferrer">
                Report an issue ↗
              </a>
              <a href="./llms.txt">llms.txt</a>
              <a href="./sitemap.xml">sitemap.xml</a>
            </div>
          </footer>
        </main>

        <aside className="right-toc" aria-label="On this page">
          <div className="toc-sticky">
            <p className="toc-title">On this page</p>
            <ul className="toc-list">
              {currentPage.headings.map((h) => (
                <li key={h.id} className={h.level === 3 ? 'toc-sub' : undefined}>
                  <a
                    href={buildHash(currentPage.id, h.id)}
                    className={`toc-link ${activeHeading === h.id ? 'active' : ''}`}
                    onClick={(e) => {
                      e.preventDefault();
                      navigate(currentPage.id, h.id);
                    }}
                  >
                    {h.title}
                  </a>
                </li>
              ))}
            </ul>
          </div>
        </aside>
      </div>

      <SearchModal open={searchOpen} onClose={() => setSearchOpen(false)} onNavigate={navigate} />
    </>
  );
}
