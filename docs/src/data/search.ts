import type { SearchHit } from '../types';
import { CONTROL_DOCS } from './controlsCatalog';
import { COOKBOOK_EXAMPLES } from './cookbook';
import { API_NAMESPACES, CLI_FLAGS, CONTROLS, DIAGNOSTICS } from './reference';
import { DOC_PAGES, FAQ_ITEMS } from './site';
import { TROUBLESHOOTING_ITEMS } from './troubleshooting';

interface IndexEntry {
  id: string;
  title: string;
  breadcrumb: string;
  badge: string;
  excerpt: string;
  pageId: SearchHit['pageId'];
  anchor?: string;
  titleLower: string;
  bodyLower: string;
}

const INDEX: IndexEntry[] = (() => {
  const entries: IndexEntry[] = [];

  for (const page of DOC_PAGES) {
    entries.push({
      id: `page-${page.id}`,
      title: page.title,
      breadcrumb: `${page.sectionLabel} / ${page.shortTitle}`,
      badge: 'Page',
      excerpt: page.summary,
      pageId: page.id,
      titleLower: `${page.title} ${page.shortTitle}`.toLowerCase(),
      bodyLower: `${page.summary} ${page.keywords.join(' ')}`.toLowerCase(),
    });
    for (const h of page.headings) {
      entries.push({
        id: `h-${page.id}-${h.id}`,
        title: h.title,
        breadcrumb: `${page.sectionLabel} / ${page.shortTitle}`,
        badge: 'Section',
        excerpt: page.summary,
        pageId: page.id,
        anchor: h.id,
        titleLower: h.title.toLowerCase(),
        bodyLower: `${page.title} ${page.keywords.join(' ')}`.toLowerCase(),
      });
    }
  }

  for (const ex of COOKBOOK_EXAMPLES) {
    entries.push({
      id: `ex-${ex.id}`,
      title: ex.title,
      breadcrumb: `Guides / Cookbook / ${ex.category}`,
      badge: 'Example',
      excerpt: ex.summary,
      pageId: 'examples',
      anchor: ex.id,
      titleLower: `${ex.title} ${ex.filename} ${ex.category}`.toLowerCase(),
      bodyLower: `${ex.summary} ${ex.highlights.join(' ')}`.toLowerCase(),
    });
  }

  for (const c of CONTROL_DOCS) {
    entries.push({
      id: `cdoc-${c.id}`,
      title: `${c.tag} — ${c.name}`,
      breadcrumb: `Reference / UI Controls / ${c.family}`,
      badge: 'Control',
      excerpt: `${c.summary} Win32: ${c.win32Class}`,
      pageId: 'ref-controls',
      anchor: c.id,
      titleLower: `${c.tag} ${c.name} ${c.aliases.join(' ')} ${c.win32Class}`.toLowerCase(),
      bodyLower: `${c.summary} ${c.attributes.map((a) => a.name).join(' ')} ${c.scriptApi.map((s) => s.member).join(' ')}`.toLowerCase(),
    });
  }

  for (const c of CONTROLS.filter((x) => x.group === 'root')) {
    entries.push({
      id: `ctrl-${c.tag}`,
      title: `${c.tag} — ${c.description}`,
      breadcrumb: 'Reference / UI Controls',
      badge: 'Root',
      excerpt: `Attributes: ${c.attrs}. Script: ${c.scriptApi}`,
      pageId: 'ref-controls',
      anchor: 'controls-table',
      titleLower: `${c.tag} ${c.aliases} ${c.description}`.toLowerCase(),
      bodyLower: `${c.attrs} ${c.scriptApi}`.toLowerCase(),
    });
  }

  for (const ns of API_NAMESPACES) {
    for (const sym of ns.symbols) {
      entries.push({
        id: `api-${ns.id}-${sym.name}`,
        title: sym.name,
        breadcrumb: `Reference / API / ${ns.name}`,
        badge: 'API',
        excerpt: `${sym.signature} — ${sym.summary}`,
        pageId: 'ref-api',
        anchor: `ns-${ns.id}`,
        titleLower: `${sym.name} ${sym.signature}`.toLowerCase(),
        bodyLower: `${ns.name} ${sym.summary} ${sym.notes ?? ''}`.toLowerCase(),
      });
    }
  }

  for (const f of CLI_FLAGS) {
    entries.push({
      id: `cli-${f.flag}`,
      title: f.flag,
      breadcrumb: 'Reference / CLI & Packaging',
      badge: 'CLI',
      excerpt: `${f.desc} (default: ${f.defaultVal})`,
      pageId: 'ref-cli',
      anchor: 'cli-flags',
      titleLower: f.flag.toLowerCase(),
      bodyLower: `${f.desc} ${f.defaultVal}`.toLowerCase(),
    });
  }

  for (const d of DIAGNOSTICS) {
    entries.push({
      id: `diag-${d.code}`,
      title: `${d.code}: ${d.title}`,
      breadcrumb: 'Reference / Errors & Warnings',
      badge: d.code,
      excerpt: `${d.trigger} Fix: ${d.fix}`,
      pageId: 'ref-diagnostics',
      anchor: 'diag-catalog',
      titleLower: `${d.code} ${d.title}`.toLowerCase(),
      bodyLower: `${d.category} ${d.trigger} ${d.fix}`.toLowerCase(),
    });
  }

  for (const ts of TROUBLESHOOTING_ITEMS) {
    entries.push({
      id: `ts-${ts.id}`,
      title: ts.symptom,
      breadcrumb: 'Resources / Troubleshooting',
      badge: 'Fix',
      excerpt: ts.fix,
      pageId: 'troubleshooting',
      anchor: ts.id,
      titleLower: `${ts.symptom} ${ts.code ?? ''}`.toLowerCase(),
      bodyLower: `${ts.causes.join(' ')} ${ts.diagnose} ${ts.fix}`.toLowerCase(),
    });
  }

  for (const faq of FAQ_ITEMS) {
    entries.push({
      id: `faq-${faq.q.slice(0, 20)}`,
      title: faq.q,
      breadcrumb: 'Resources / FAQ',
      badge: 'FAQ',
      excerpt: faq.a,
      pageId: 'faq',
      anchor: 'faq-list',
      titleLower: faq.q.toLowerCase(),
      bodyLower: faq.a.toLowerCase(),
    });
  }

  return entries;
})();

export function searchDocs(rawQuery: string, limit = 16): SearchHit[] {
  const q = rawQuery.trim().toLowerCase();
  if (!q) return [];
  const terms = q.split(/\s+/).filter(Boolean);
  const hits: SearchHit[] = [];

  for (const item of INDEX) {
    let score = 0;
    let matchedAll = true;

    for (const term of terms) {
      const inTitle = item.titleLower.includes(term);
      const inBody = item.bodyLower.includes(term);
      if (!inTitle && !inBody) {
        matchedAll = false;
        break;
      }
      if (item.titleLower === term || item.badge.toLowerCase() === term) {
        score += 120;
      } else if (item.titleLower.startsWith(term)) {
        score += 65;
      } else if (inTitle) {
        score += 40;
      }
      if (inBody) {
        score += 12;
      }
    }

    if (matchedAll && score > 0) {
      if (item.badge === 'Example') score += 10;
      if (item.badge === 'Page') score += 8;
      if (item.badge === 'API' || item.badge === 'Control') score += 6;
      hits.push({
        id: item.id,
        title: item.title,
        breadcrumb: item.breadcrumb,
        badge: item.badge,
        excerpt: item.excerpt,
        pageId: item.pageId,
        anchor: item.anchor,
        score,
      });
    }
  }

  hits.sort((a, b) => b.score - a.score || a.title.localeCompare(b.title));
  return hits.slice(0, limit);
}
