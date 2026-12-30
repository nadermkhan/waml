import type { ReactNode } from 'react';

interface CalloutProps {
  kind: 'note' | 'tip' | 'important' | 'warning';
  title?: string;
  children: ReactNode;
}

const LABELS: Record<CalloutProps['kind'], string> = {
  note: 'Note',
  tip: 'Tip',
  important: 'Important',
  warning: 'Warning',
};

export function Callout({ kind, title, children }: CalloutProps) {
  return (
    <aside className={`callout callout-${kind}`} aria-label={title ?? LABELS[kind]}>
      <p className="callout-label">{title ?? LABELS[kind]}</p>
      <div className="callout-body">{children}</div>
    </aside>
  );
}
