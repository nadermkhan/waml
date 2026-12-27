import { useState } from 'react';

interface CodeBlockProps {
  code: string;
  label: string;
  variant?: 'default' | 'diag';
}

export function CodeBlock({ code, label, variant = 'default' }: CodeBlockProps) {
  const [copied, setCopied] = useState(false);

  const handleCopy = async () => {
    try {
      await navigator.clipboard.writeText(code);
      setCopied(true);
      window.setTimeout(() => setCopied(false), 1600);
    } catch {
      setCopied(false);
    }
  };

  return (
    <div className={`code-wrap ${variant === 'diag' ? 'code-diag' : ''}`}>
      <div className="code-head">
        <span className="code-label">{label}</span>
        <button
          type="button"
          className="copy-btn"
          onClick={handleCopy}
          aria-label={`Copy ${label} snippet`}
        >
          {copied ? 'Copied' : 'Copy'}
        </button>
      </div>
      <pre className="code-pre">
        <code>{code}</code>
      </pre>
    </div>
  );
}
