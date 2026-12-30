export type SectionId = 'essentials' | 'guides' | 'reference' | 'resources';

export type PageId =
  | 'overview'
  | 'get-started'
  | 'architecture'
  | 'guide-ui'
  | 'guide-language'
  | 'guide-runtime'
  | 'guide-system'
  | 'ref-controls'
  | 'ref-api'
  | 'ref-cli'
  | 'ref-diagnostics'
  | 'troubleshooting'
  | 'research'
  | 'faq';

export interface TocHeading {
  id: string;
  title: string;
  level: 2 | 3;
}

export interface DocPageMeta {
  id: PageId;
  route: string;
  section: SectionId;
  sectionLabel: string;
  title: string;
  shortTitle: string;
  summary: string;
  audience: 'All developers' | 'Getting started' | 'App builders' | 'Systems & compiler';
  headings: TocHeading[];
  keywords: string[];
}

export interface SpecItem {
  label: string;
  value: string;
  note: string;
}

export interface ControlItem {
  num: string;
  tag: string;
  aliases: string;
  win32: string;
  scriptApi: string;
  attrs: string;
  group: 'root' | 'standard' | 'comctl6' | 'graphics';
}

export interface GalleryTab {
  id: 'inputs' | 'ranges' | 'collections' | 'unicode' | 'dark-gfx';
  label: string;
  title: string;
  summary: string;
  image: string;
  imageAlt: string;
  caption: string;
  codeLabel: string;
  code: string;
  tips: string[];
}

export interface ApiParam {
  name: string;
  type: string;
  required: boolean;
  desc: string;
}

export interface ApiSymbol {
  name: string;
  signature: string;
  returns: string;
  summary: string;
  params?: ApiParam[];
  notes?: string;
  example?: string;
}

export interface ApiNamespace {
  id: string;
  name: string;
  header: string;
  runtimeFile: string;
  summary: string;
  symbols: ApiSymbol[];
}

export interface CliFlag {
  flag: string;
  defaultVal: string;
  desc: string;
}

export interface DiagItem {
  code: string;
  kind: 'error' | 'warning';
  category: 'Lexer' | 'Markup & Schema' | 'Script & Types' | 'Modules & Assets' | 'Static Lint';
  title: string;
  trigger: string;
  fix: string;
}

export interface ResearchRef {
  id: number;
  area:
    | 'Diagnostics & IDE'
    | 'Optimization & Compaction'
    | 'Types & DSL Safety'
    | 'Memory & Concurrency'
    | 'GUI & Reactivity'
    | 'Security, Daemons & Parsing';
  authors: string;
  year: string;
  title: string;
  venue: string;
  usage: string;
  sourceFile: string;
}

export interface TroubleshootItem {
  id: string;
  symptom: string;
  code?: string;
  causes: string[];
  diagnose: string;
  fix: string;
  verify: string;
  snippet?: { label: string; code: string };
}

export interface FaqItem {
  q: string;
  a: string;
}

export interface SearchHit {
  id: string;
  title: string;
  breadcrumb: string;
  badge: string;
  excerpt: string;
  pageId: PageId;
  anchor?: string;
  score: number;
}
