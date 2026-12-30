export type SectionId = 'essentials' | 'guides' | 'reference' | 'resources';

export type PageId =
  | 'overview'
  | 'get-started'
  | 'tutorials'
  | 'guide-ui'
  | 'guide-language'
  | 'guide-concurrency'
  | 'guide-system'
  | 'examples'
  | 'ref-controls'
  | 'ref-api'
  | 'ref-cli'
  | 'ref-diagnostics'
  | 'troubleshooting'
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
  audience: 'All developers' | 'Getting started' | 'App builders';
  headings: TocHeading[];
  keywords: string[];
}

export interface SpecItem {
  label: string;
  value: string;
  note: string;
}

export interface ControlItem {
  tag: string;
  aliases: string;
  description: string;
  scriptApi: string;
  attrs: string;
  group: 'root' | 'standard' | 'comctl6' | 'graphics';
}

export type ControlFamilyId =
  | 'actions'
  | 'inputs'
  | 'ranges'
  | 'collections'
  | 'containers'
  | 'graphics';

export interface ControlFamilyMeta {
  id: ControlFamilyId;
  title: string;
  shortTitle: string;
  summary: string;
  doodle: string;
  doodleAlt: string;
  doodleCaption: string;
}

export interface ControlPropSpec {
  name: string;
  type: string;
  defaultVal: string;
  desc: string;
}

export interface ControlApiMember {
  member: string;
  returns: string;
  desc: string;
}

export interface ControlEventSpec {
  name: string;
  trigger: string;
}

export interface ControlDocSpec {
  id: string;
  tag: string;
  name: string;
  aliases: string[];
  family: ControlFamilyId;
  win32Class: string;
  picture: string;
  pictureAlt: string;
  summary: string;
  whenToUse: string[];
  avoidWhen: string[];
  attributes: ControlPropSpec[];
  scriptApi: ControlApiMember[];
  events: ControlEventSpec[];
  keyboard: string;
  exampleLabel: string;
  exampleCode: string;
}

export interface GalleryTab {
  id: 'inputs' | 'ranges' | 'collections' | 'panels' | 'unicode' | 'dark-gfx';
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

export interface CookbookExample {
  id: string;
  category: 'Desktop UI' | 'Database' | 'Networking' | 'Graphics' | 'Background & Admin';
  title: string;
  summary: string;
  filename: string;
  compileCmd: string;
  highlights: string[];
  code: string;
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
  category: 'Syntax' | 'Markup' | 'Types & Script' | 'Modules & Assets' | 'Warnings';
  title: string;
  trigger: string;
  fix: string;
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
