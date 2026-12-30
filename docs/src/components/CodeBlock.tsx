import { useState } from 'react';

interface CodeBlockProps {
  code: string;
  label: string;
  variant?: 'default' | 'diag';
}

export function CodeBlock({ code, label, variant = 'default' }: CodeBlockProps) {
  const [status, setStatus] = useState<'idle' | 'copied' | 'failed'>('idle');

  const handleCopy = async () => {
    try {
      await navigator.clipboard.writeText(code);
      setStatus('copied');
      window.setTimeout(() => setStatus('idle'), 1800);
    } catch {
      setStatus('failed');
      window.setTimeout(() => setStatus('idle'), 2000);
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
          aria-label={`Copy ${label} code`}
        >
          {status === 'copied' ? 'Copied' : status === 'failed' ? 'Copy failed' : 'Copy'}
        </button>
      </div>
      <span className="sr-only" aria-live="polite">
        {status === 'copied' ? `${label} copied to clipboard` : ''}
      </span>
      <pre className="code-pre">
        <code>{code}</code>
      </pre>
    </div>
  );
}
