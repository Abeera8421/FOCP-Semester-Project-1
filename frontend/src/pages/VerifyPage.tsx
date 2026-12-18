import { useEffect, useRef, useState } from 'react';
import gsap from 'gsap';
import {
  CheckCircle2,
  RefreshCw,
  ShieldAlert,
  ShieldCheck,
  XCircle,
} from 'lucide-react';
import type { VerifyResponse } from '../api/client';
import { api } from '../api/client';

interface VerifyPageProps {
  onNotify: (type: 'success' | 'error' | 'info', message: string) => void;
}

const CHECK_DESCRIPTIONS = [
  {
    key: 'blockNumber' as const,
    title: '1. Sequential Block Numbering',
    description:
      'Confirms every block index increments strictly from Genesis (#0, #1, #2...) with no gaps or reordered nodes.',
  },
  {
    key: 'previousHash' as const,
    title: '2. Cryptographic Chain Link (prevHash)',
    description:
      'Verifies each block stores the exact 64-bit ARX hash of its predecessor, locking the singly-linked ledger.',
  },
  {
    key: 'merkleRoot' as const,
    title: '3. Merkle Root Integrity',
    description:
      'Recomputes the binary Merkle tree over all transactions in the block to detect any altered amount, receiver, or ticket ID.',
  },
  {
    key: 'blockHash' as const,
    title: '4. Block Header Hash Match',
    description:
      'Re-hashes blockNumber, timestamp, previousHash, merkleRoot, and nonce to ensure the stored block hash was not forged.',
  },
  {
    key: 'powDifficulty' as const,
    title: '5. Proof-of-Work Difficulty Target',
    description:
      'Checks that the block hash satisfies the required leading-zero difficulty prefix solved by the miner.',
  },
  {
    key: 'signatures' as const,
    title: '6. Transaction Signature Validity',
    description:
      'Validates every transaction signature against the sender wallet public key (and COINBASE network seals).',
  },
];

export function VerifyPage({ onNotify }: VerifyPageProps) {
  const listRef = useRef<HTMLDivElement>(null);
  const [result, setResult] = useState<VerifyResponse | null>(null);
  const [loading, setLoading] = useState(false);

  const runVerify = async () => {
    setLoading(true);
    try {
      const res = await api.verifyChain();
      setResult(res);
      if (res.allValid) {
        onNotify(
          'success',
          `6-point verifier passed across all ${res.totalBlocks} blocks.`
        );
      } else {
        onNotify('error', 'Verification failed on one or more blocks!');
      }
    } catch (err) {
      onNotify(
        'error',
        err instanceof Error ? err.message : 'Failed to verify blockchain'
      );
    } finally {
      setLoading(false);
    }
  };

  useEffect(() => {
    void runVerify();
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  useEffect(() => {
    if (!result) return;
    const ctx = gsap.context(() => {
      gsap.from('.verify-check-card', {
        y: 14,
        opacity: 0,
        duration: 0.4,
        stagger: 0.07,
        ease: 'power2.out',
        clearProps: 'transform,opacity',
      });
    }, listRef);
    return () => ctx.revert();
  }, [result]);

  const checkPassedGlobally = (key: keyof VerifyResponse['blocks'][0]['checks']) => {
    if (!result || result.blocks.length === 0) return true;
    return result.blocks.every((b) => b.checks[key]);
  };

  return (
    <div ref={listRef} className="space-y-6">
      <div className="rounded-2xl bg-slate-900/70 border border-slate-800 p-5 flex flex-wrap items-center justify-between gap-4">
        <div className="flex items-center gap-3">
          {result?.allValid ? (
            <ShieldCheck className="h-7 w-7 text-emerald-400" />
          ) : (
            <ShieldAlert className="h-7 w-7 text-rose-400" />
          )}
          <div>
            <h2 className="text-lg font-semibold text-slate-100">
              6-Point Blockchain Integrity Verifier
            </h2>
            <p className="text-xs text-slate-400">
              {result
                ? result.allValid
                  ? `All ${result.totalBlocks} blocks in the ledger are 100% valid and untampered.`
                  : 'ALERT: Integrity violation detected in the blockchain!'
                : 'Running cryptographic verification...'}
            </p>
          </div>
        </div>

        <button
          type="button"
          onClick={runVerify}
          disabled={loading}
          className="inline-flex items-center gap-2 rounded-xl bg-emerald-500 hover:bg-emerald-400 disabled:opacity-50 px-4 py-2 text-sm font-semibold text-slate-950 transition-colors"
        >
          <RefreshCw className={`h-4 w-4 ${loading ? 'animate-spin' : ''}`} />
          {loading ? 'Verifying...' : 'Re-run 6-Point Verifier'}
        </button>
      </div>

      {/* 6 Checklist Cards */}
      <div className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-4">
        {CHECK_DESCRIPTIONS.map((item) => {
          const passed = checkPassedGlobally(item.key);
          return (
            <div
              key={item.key}
              className={`verify-check-card rounded-2xl border p-5 space-y-2 ${
                passed
                  ? 'bg-slate-900/75 border-emerald-500/35'
                  : 'bg-rose-950/20 border-rose-500/50'
              }`}
            >
              <div className="flex items-center justify-between gap-2">
                <h3 className="text-sm font-semibold text-slate-100">
                  {item.title}
                </h3>
                {passed ? (
                  <CheckCircle2 className="h-5 w-5 text-emerald-400 shrink-0" />
                ) : (
                  <XCircle className="h-5 w-5 text-rose-400 shrink-0" />
                )}
              </div>
              <p className="text-xs text-slate-400 leading-relaxed">
                {item.description}
              </p>
              <div className="pt-1">
                <span
                  className={`inline-block rounded-full px-2.5 py-0.5 text-[11px] font-mono font-semibold ${
                    passed
                      ? 'bg-emerald-500/15 text-emerald-300'
                      : 'bg-rose-500/15 text-rose-300'
                  }`}
                >
                  {passed ? 'ALL BLOCKS PASSED' : 'FAILED ON BLOCK(S)'}
                </span>
              </div>
            </div>
          );
        })}
      </div>

      {/* Per-Block Breakdown */}
      {result && (
        <div className="rounded-2xl bg-slate-900/70 border border-slate-800 p-5">
          <h3 className="text-sm font-semibold text-slate-200 mb-3">
            Per-Block Audit Log
          </h3>
          <div className="space-y-2">
            {result.blocks.map((b) => (
              <div
                key={b.blockNumber}
                className="flex flex-wrap items-center justify-between gap-2 rounded-xl bg-slate-950/80 border border-slate-800 px-4 py-3 text-xs font-mono"
              >
                <div className="flex items-center gap-3">
                  <span
                    className={`rounded-md px-2 py-0.5 font-bold ${
                      b.valid
                        ? 'bg-emerald-500/15 text-emerald-300'
                        : 'bg-rose-500/15 text-rose-300'
                    }`}
                  >
                    {b.valid ? '[VALID]' : '[INVALID]'}
                  </span>
                  <span className="text-slate-100 font-semibold">
                    Block #{b.blockNumber}
                  </span>
                  <span className="text-cyan-300">{b.hash}</span>
                </div>
                {b.reason && <span className="text-rose-400">{b.reason}</span>}
              </div>
            ))}
          </div>
        </div>
      )}
    </div>
  );
}
