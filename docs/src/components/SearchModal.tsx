import { useEffect, useMemo, useRef, useState } from 'react';
import { searchDocs } from '../data/search';
import type { PageId } from '../types';

interface SearchModalProps {
  open: boolean;
  onClose: () => void;
  onNavigate: (pageId: PageId, anchor?: string) => void;
}

const SUGGESTIONS = ['E0207', 'task.run', 'db.insert', 'defer', 'embed:', '--check --json', '<dialog>', 'state'];

export function SearchModal({ open, onClose, onNavigate }: SearchModalProps) {
  const [query, setQuery] = useState('');
  const [activeIdx, setActiveIdx] = useState(0);
  const inputRef = useRef<HTMLInputElement>(null);

  const hits = useMemo(() => searchDocs(query, 16), [query]);

  useEffect(() => {
    if (open) {
      setActiveIdx(0);
      window.setTimeout(() => inputRef.current?.focus(), 10);
    }
  }, [open]);

  useEffect(() => {
    setActiveIdx(0);
  }, [query]);

  if (!open) return null;

  const selectHit = (idx: number) => {
    const hit = hits[idx];
    if (!hit) return;
    onNavigate(hit.pageId, hit.anchor);
    setQuery('');
    onClose();
  };

  return (
    <div
      className="search-backdrop"
      role="dialog"
      aria-modal="true"
      aria-label="Search Waml documentation"
      onClick={(e) => {
        if (e.target === e.currentTarget) onClose();
      }}
    >
      <div className="search-dialog">
        <div className="search-dialog-head">
          <label htmlFor="docs-search-input" className="sr-only">
            Search pages, APIs, controls, CLI flags, and diagnostics
          </label>
          <input
            id="docs-search-input"
            ref={inputRef}
            type="search"
            className="search-dialog-input"
            placeholder="Search controls, APIs, CLI flags, E0207, defer..."
            value={query}
            onChange={(e) => setQuery(e.target.value)}
            onKeyDown={(e) => {
              if (e.key === 'Escape') {
                e.preventDefault();
                onClose();
              } else if (e.key === 'ArrowDown') {
                e.preventDefault();
                setActiveIdx((i) => Math.min(i + 1, Math.max(0, hits.length - 1)));
              } else if (e.key === 'ArrowUp') {
                e.preventDefault();
                setActiveIdx((i) => Math.max(0, i - 1));
              } else if (e.key === 'Enter' && hits.length > 0) {
                e.preventDefault();
                selectHit(activeIdx);
              }
            }}
          />
          <button type="button" className="dialog-close-btn" onClick={onClose} aria-label="Close search">
            Esc
          </button>
        </div>

        <div className="search-dialog-body" aria-live="polite">
          {!query.trim() ? (
            <div className="search-empty">
              <p className="search-hint-label">Popular lookups</p>
              <div className="chip-row">
                {SUGGESTIONS.map((s) => (
                  <button key={s} type="button" className="filter-btn" onClick={() => setQuery(s)}>
                    {s}
                  </button>
                ))}
              </div>
            </div>
          ) : hits.length === 0 ? (
            <div className="search-empty">
              <p>
                No documentation pages, API symbols, controls, or diagnostics matched{' '}
                <strong>&ldquo;{query.trim()}&rdquo;</strong>.
              </p>
              <p className="muted-sm">Try searching for:</p>
              <div className="chip-row">
                {SUGGESTIONS.slice(0, 5).map((s) => (
                  <button key={s} type="button" className="filter-btn" onClick={() => setQuery(s)}>
                    {s}
                  </button>
                ))}
              </div>
            </div>
          ) : (
            <ul className="search-hit-list" role="listbox" aria-label="Search results">
              {hits.map((hit, idx) => (
                <li key={hit.id} role="option" aria-selected={idx === activeIdx}>
                  <button
                    type="button"
                    className={`search-hit-btn ${idx === activeIdx ? 'active' : ''}`}
                    onMouseEnter={() => setActiveIdx(idx)}
                    onClick={() => selectHit(idx)}
                  >
                    <div className="search-hit-top">
                      <span className="hit-badge">{hit.badge}</span>
                      <span className="hit-title">{hit.title}</span>
                      <span className="hit-crumb">{hit.breadcrumb}</span>
                    </div>
                    <p className="hit-excerpt">{hit.excerpt}</p>
                  </button>
                </li>
              ))}
            </ul>
          )}
        </div>
      </div>
    </div>
  );
}
