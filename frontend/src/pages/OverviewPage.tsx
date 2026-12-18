import { useEffect, useRef, useState } from 'react';
import gsap from 'gsap';
import {
  Blocks,
  Cpu,
  ShieldCheck,
  ShieldAlert,
  Pickaxe,
  Wallet as WalletIcon,
  Ticket as TicketIcon,
  Clock,
  CheckCircle2,
  XCircle,
  Sparkles,
} from 'lucide-react';
import type {
  Block,
  SystemState,
  VerifyResponse,
  Wallet,
} from '../api/client';
import { api } from '../api/client';
import { BlockDrawer } from '../components/BlockDrawer';

interface OverviewPageProps {
  state: SystemState | null;
  blocks: Block[];
  wallets: Wallet[];
  onRefresh: () => Promise<void>;
  onNotify: (type: 'success' | 'error' | 'info', message: string) => void;
}

function truncateHash(h: string) {
  if (!h || h.length <= 12) return h;
  return `${h.slice(0, 6)}...${h.slice(-6)}`;
}

export function OverviewPage({
  state,
  blocks,
  wallets,
  onRefresh,
  onNotify,
}: OverviewPageProps) {
  const containerRef = useRef<HTMLDivElement>(null);
  const [selectedBlock, setSelectedBlock] = useState<Block | null>(null);
  const [hoveredIndex, setHoveredIndex] = useState<number | null>(null);
  const [minerId, setMinerId] = useState<string>('');
  const [mining, setMining] = useState(false);
  const [scrambleHash, setScrambleHash] = useState('0000000000000000');
  const [scrambleNonce, setScrambleNonce] = useState(0);
  const [verifying, setVerifying] = useState(false);
  const [verifyResult, setVerifyResult] = useState<VerifyResponse | null>(null);
  const [scannedUpTo, setScannedUpTo] = useState<number>(-1);

  useEffect(() => {
    if (!minerId && wallets.length > 0) {
      setMinerId(wallets[0].walletId);
    }
  }, [wallets, minerId]);

  // GSAP entrance animation for KPI strip and block cards
  useEffect(() => {
    const ctx = gsap.context(() => {
      gsap.from('.kpi-card', {
        y: 16,
        opacity: 0,
        duration: 0.45,
        stagger: 0.06,
        ease: 'power2.out',
        clearProps: 'transform,opacity',
      });

      gsap.from('.chain-block-card', {
        x: 24,
        opacity: 0,
        duration: 0.45,
        stagger: 0.08,
        ease: 'power2.out',
        clearProps: 'transform,opacity',
      });

      gsap.fromTo(
        '.chain-connector-line',
        { strokeDashoffset: 48 },
        {
          strokeDashoffset: 0,
          duration: 0.8,
          stagger: 0.08,
          ease: 'power1.inOut',
        }
      );
    }, containerRef);

    return () => ctx.revert();
  }, [blocks.length]);

  // GSAP animated number counters on KPI strip
  useEffect(() => {
    if (!state) return;
    const ctx = gsap.context(() => {
      document.querySelectorAll<HTMLElement>('.kpi-value').forEach((el) => {
        const target = Number(el.dataset.target ?? '0');
        const decimals = Number(el.dataset.decimals ?? '0');
        const counter = { val: 0 };
        gsap.to(counter, {
          val: target,
          duration: 0.7,
          ease: 'power2.out',
          onUpdate: () => {
            el.textContent =
              decimals > 0
                ? counter.val.toFixed(decimals)
                : Math.round(counter.val).toLocaleString();
          },
        });
      });
    }, containerRef);

    return () => ctx.revert();
  }, [state]);

  // Scramble effect while mining
  useEffect(() => {
    if (!mining) return;
    const hex = '0123456789abcdef';
    const interval = setInterval(() => {
      let s = '';
      for (let i = 0; i < 16; i++) {
        s += hex[Math.floor(Math.random() * 16)];
      }
      setScrambleHash(s);
      setScrambleNonce((n) => n + Math.floor(Math.random() * 37) + 1);
    }, 65);
    return () => clearInterval(interval);
  }, [mining]);

  const handleMine = async () => {
    const activeMiner = minerId || wallets[0]?.walletId;
    if (!activeMiner) {
      onNotify('error', 'Create at least one wallet before mining a block.');
      return;
    }

    setMining(true);
    try {
      const res = await api.mineBlock(activeMiner);
      await onRefresh();
      onNotify(
        'success',
        `Mined Block #${res.block.index} (nonce ${res.block.nonce}, ${res.attempts} PoW attempts)`
      );
    } catch (err) {
      onNotify('error', err instanceof Error ? err.message : 'Mining failed');
    } finally {
      setMining(false);
    }
  };

  const handleVerify = async () => {
    setVerifying(true);
    setScannedUpTo(-1);
    try {
      const res = await api.verifyChain();
      setVerifyResult(res);
      // Sequential scan across blocks
      for (let i = 0; i < res.blocks.length; i++) {
        setScannedUpTo(i);
        await new Promise((r) => setTimeout(r, 220));
      }
      if (res.allValid) {
        onNotify(
          'success',
          `All ${res.totalBlocks} blocks passed 6-point verification.`
        );
      } else {
        onNotify('error', 'Blockchain integrity alert: tampering detected!');
      }
    } catch (err) {
      onNotify(
        'error',
        err instanceof Error ? err.message : 'Verification failed'
      );
    } finally {
      setVerifying(false);
    }
  };

  const kpis = [
    {
      label: 'Blocks in Chain',
      value: state?.blockCount ?? blocks.length,
      decimals: 0,
      icon: Blocks,
      accent: 'text-cyan-400',
    },
    {
      label: 'Wallets',
      value: state?.walletCount ?? 0,
      decimals: 0,
      icon: WalletIcon,
      accent: 'text-emerald-400',
    },
    {
      label: 'Issued Tickets',
      value: state?.ticketCount ?? 0,
      decimals: 0,
      icon: TicketIcon,
      accent: 'text-violet-400',
    },
    {
      label: 'Pending Mempool',
      value: state?.mempoolCount ?? 0,
      decimals: 0,
      icon: Clock,
      accent: 'text-amber-400',
    },
    {
      label: 'Confirmed Txs',
      value: state?.totalTxConfirmed ?? 0,
      decimals: 0,
      icon: CheckCircle2,
      accent: 'text-emerald-400',
    },
    {
      label: 'Total Fees (PKR)',
      value: state?.totalFeesCollected ?? 0,
      decimals: 2,
      icon: Cpu,
      accent: 'text-cyan-300',
    },
  ];

  return (
    <div ref={containerRef} className="space-y-6">
      {/* Top KPI Strip */}
      <div className="grid grid-cols-2 sm:grid-cols-3 lg:grid-cols-6 gap-3">
        {kpis.map((item) => {
          const Icon = item.icon;
          return (
            <div
              key={item.label}
              className="kpi-card rounded-xl bg-slate-900/75 border border-slate-800/90 p-4 shadow-sm"
            >
              <div className="flex items-center justify-between text-xs text-slate-400">
                <span>{item.label}</span>
                <Icon className={`h-4 w-4 ${item.accent}`} />
              </div>
              <div
                className="kpi-value mt-2 font-mono text-2xl font-bold text-slate-100"
                data-target={item.value}
                data-decimals={item.decimals}
              >
                {item.decimals > 0
                  ? item.value.toFixed(item.decimals)
                  : item.value.toLocaleString()}
              </div>
            </div>
          );
        })}
      </div>

      {/* Quick Actions Bar */}
      <div className="flex flex-wrap items-center justify-between gap-4 rounded-2xl bg-slate-900/70 border border-slate-800 p-4">
        <div className="flex flex-wrap items-center gap-3">
          <div className="flex items-center gap-2">
            <label
              htmlFor="miner-select"
              className="text-xs font-medium text-slate-400"
            >
              Miner Wallet:
            </label>
            <select
              id="miner-select"
              value={minerId}
              onChange={(e) => setMinerId(e.target.value)}
              className="rounded-lg bg-slate-950 border border-slate-700 px-3 py-1.5 text-sm font-mono text-slate-100 focus:border-cyan-500 focus:outline-none"
            >
              {wallets.length === 0 ? (
                <option value="">No wallets yet</option>
              ) : (
                wallets.map((w) => (
                  <option key={w.walletId} value={w.walletId}>
                    {w.walletId} ({w.ownerName})
                  </option>
                ))
              )}
            </select>
          </div>

          <button
            onClick={handleMine}
            disabled={mining || wallets.length === 0}
            className="inline-flex items-center gap-2 rounded-xl bg-cyan-500 hover:bg-cyan-400 disabled:opacity-50 disabled:cursor-not-allowed px-4 py-2 text-sm font-semibold text-slate-950 transition-colors shadow-lg shadow-cyan-500/20"
          >
            <Pickaxe className={`h-4 w-4 ${mining ? 'animate-spin' : ''}`} />
            {mining ? 'Mining PoW Block...' : 'Mine Next Block'}
          </button>

          <button
            onClick={handleVerify}
            disabled={verifying}
            className="inline-flex items-center gap-2 rounded-xl bg-emerald-500/15 hover:bg-emerald-500/25 border border-emerald-500/40 px-4 py-2 text-sm font-semibold text-emerald-300 transition-colors"
          >
            <ShieldCheck className="h-4 w-4" />
            {verifying ? 'Scanning Chain...' : 'Verify Chain'}
          </button>
        </div>

        <div className="text-xs font-mono text-slate-400 flex items-center gap-4">
          <span>Difficulty: {state?.difficulty ?? 3} leading zeros</span>
          <span>Reward: {state?.miningReward ?? 50} PKR</span>
        </div>
      </div>

      {/* Live PoW Mining Pulse Indicator */}
      {mining && (
        <div className="rounded-xl border border-cyan-500/40 bg-cyan-950/30 p-4 flex flex-wrap items-center justify-between gap-4 animate-pulse">
          <div className="flex items-center gap-3">
            <Sparkles className="h-5 w-5 text-cyan-400" />
            <div>
              <p className="text-sm font-semibold text-cyan-200">
                Solving Proof-of-Work Puzzle...
              </p>
              <p className="text-xs text-cyan-400/80">
                Searching for 64-bit ARX digest starting with{' '}
                {'0'.repeat(state?.difficulty ?? 3)}
              </p>
            </div>
          </div>
          <div className="font-mono text-xs text-cyan-300 space-x-4">
            <span>Nonce: {scrambleNonce}</span>
            <span>Hash: {scrambleHash}</span>
          </div>
        </div>
      )}

      {/* Horizontal Scrollable Visual Blockchain Explorer */}
      <section className="rounded-2xl bg-slate-900/60 border border-slate-800 p-5">
        <div className="flex items-center justify-between mb-4">
          <div>
            <h2 className="text-base font-semibold text-slate-100">
              Visual Blockchain Explorer (`Block* next` Linked List)
            </h2>
            <p className="text-xs text-slate-400 mt-0.5">
              Hover a block to highlight its cryptographic{' '}
              <code className="text-cyan-300">prevHash → hash</code> link. Click
              any block to inspect full hashes and transactions.
            </p>
          </div>
          <span className="rounded-full bg-slate-800 px-3 py-1 text-xs font-mono text-slate-300">
            {blocks.length} {blocks.length === 1 ? 'Block' : 'Blocks'}
          </span>
        </div>

        <div className="chain-scroll flex items-center gap-0 overflow-x-auto pb-3 pt-1">
          {blocks.map((block, idx) => {
            const isHovered = hoveredIndex === block.index;
            const isPrevHighlighted = hoveredIndex === block.index + 1;
            const verifyBlock = verifyResult?.blocks.find(
              (b) => b.blockNumber === block.index
            );
            const showScan =
              verifyResult && idx <= scannedUpTo && verifyBlock !== undefined;

            let borderClass = 'border-slate-800 hover:border-cyan-500/60';
            if (showScan && verifyBlock) {
              borderClass = verifyBlock.valid
                ? 'border-emerald-500/80 shadow-lg shadow-emerald-500/10'
                : 'border-rose-500/80 shadow-lg shadow-rose-500/15';
            } else if (isHovered || isPrevHighlighted) {
              borderClass = 'border-cyan-400 shadow-lg shadow-cyan-500/15';
            }

            return (
              <div key={block.index} className="flex items-center shrink-0">
                <button
                  type="button"
                  onClick={() => setSelectedBlock(block)}
                  onMouseEnter={() => setHoveredIndex(block.index)}
                  onMouseLeave={() => setHoveredIndex(null)}
                  className={`chain-block-card text-left w-72 rounded-2xl bg-slate-950/90 border p-4 transition-all duration-200 cursor-pointer ${borderClass}`}
                >
                  <div className="flex items-center justify-between">
                    <span className="inline-flex items-center gap-1.5 font-mono text-sm font-bold text-slate-100">
                      <span className="h-2 w-2 rounded-full bg-cyan-400" />
                      {block.index === 0
                        ? 'Genesis #0'
                        : `Block #${block.index}`}
                    </span>

                    <div className="flex items-center gap-1.5">
                      {showScan && verifyBlock && (
                        <span
                          className={`inline-flex items-center gap-1 rounded-full px-2 py-0.5 text-[10px] font-mono font-semibold ${
                            verifyBlock.valid
                              ? 'bg-emerald-500/20 text-emerald-300'
                              : 'bg-rose-500/20 text-rose-300'
                          }`}
                        >
                          {verifyBlock.valid ? (
                            <ShieldCheck className="h-3 w-3" />
                          ) : (
                            <ShieldAlert className="h-3 w-3" />
                          )}
                          {verifyBlock.valid ? 'VALID' : 'TAMPERED'}
                        </span>
                      )}
                      <span className="rounded-md bg-slate-800 px-2 py-0.5 text-[11px] font-mono text-slate-300">
                        {block.transactionCount} tx
                      </span>
                    </div>
                  </div>

                  <div className="mt-3 space-y-1.5 font-mono text-xs">
                    <div className="flex justify-between gap-2">
                      <span className="text-slate-500">Hash:</span>
                      <span className="text-emerald-300">
                        {truncateHash(block.hash)}
                      </span>
                    </div>
                    <div className="flex justify-between gap-2">
                      <span className="text-slate-500">Prev:</span>
                      <span
                        className={
                          isHovered ? 'text-cyan-300 font-semibold' : 'text-slate-300'
                        }
                      >
                        {truncateHash(block.prevHash)}
                      </span>
                    </div>
                    <div className="flex justify-between gap-2">
                      <span className="text-slate-500">Merkle:</span>
                      <span className="text-amber-300">
                        {truncateHash(block.merkleRoot)}
                      </span>
                    </div>
                    <div className="flex justify-between gap-2 pt-1 border-t border-slate-800/80 text-[11px] text-slate-400">
                      <span>Nonce: {block.nonce}</span>
                      <span>
                        {new Date(block.timestamp * 1000).toLocaleTimeString()}
                      </span>
                    </div>
                  </div>
                </button>

                {/* Animated SVG Arrow Link between blocks */}
                {idx < blocks.length - 1 && (
                  <div className="px-1 flex items-center shrink-0">
                    <svg
                      width="48"
                      height="24"
                      viewBox="0 0 48 24"
                      fill="none"
                      className="overflow-visible"
                    >
                      <line
                        x1="2"
                        y1="12"
                        x2="38"
                        y2="12"
                        stroke={
                          hoveredIndex === blocks[idx + 1].index
                            ? '#22d3ee'
                            : '#334155'
                        }
                        strokeWidth="2.5"
                        strokeDasharray="6 4"
                        className="chain-connector-line transition-colors"
                      />
                      <polygon
                        points="36,6 46,12 36,18"
                        fill={
                          hoveredIndex === blocks[idx + 1].index
                            ? '#22d3ee'
                            : '#475569'
                        }
                      />
                    </svg>
                  </div>
                )}
              </div>
            );
          })}
        </div>
      </section>

      {/* Inline 6-Point Verification Result Summary */}
      {verifyResult && (
        <section className="rounded-2xl bg-slate-900/70 border border-slate-800 p-5">
          <div className="flex items-center justify-between mb-4">
            <div className="flex items-center gap-2.5">
              {verifyResult.allValid ? (
                <ShieldCheck className="h-5 w-5 text-emerald-400" />
              ) : (
                <ShieldAlert className="h-5 w-5 text-rose-400" />
              )}
              <h3 className="text-sm font-semibold text-slate-100">
                6-Point Chain Verification Results ({verifyResult.totalBlocks}{' '}
                Blocks)
              </h3>
            </div>
            <span
              className={`rounded-full px-3 py-1 text-xs font-mono font-semibold ${
                verifyResult.allValid
                  ? 'bg-emerald-500/15 text-emerald-300 border border-emerald-500/30'
                  : 'bg-rose-500/15 text-rose-300 border border-rose-500/30'
              }`}
            >
              {verifyResult.allValid ? 'CHAIN VALID' : 'INTEGRITY COMPROMISED'}
            </span>
          </div>

          <div className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-3">
            {verifyResult.blocks.map((b) => (
              <div
                key={b.blockNumber}
                className={`rounded-xl border p-3.5 text-xs ${
                  b.valid
                    ? 'bg-slate-950/70 border-emerald-500/30'
                    : 'bg-rose-950/20 border-rose-500/40'
                }`}
              >
                <div className="flex items-center justify-between font-mono font-semibold mb-2">
                  <span className="text-slate-100">Block #{b.blockNumber}</span>
                  <span className={b.valid ? 'text-emerald-400' : 'text-rose-400'}>
                    {b.valid ? 'PASS' : 'FAIL'}
                  </span>
                </div>
                <div className="grid grid-cols-2 gap-1.5 text-[11px] text-slate-300">
                  {[
                    ['Index Order', b.checks.blockNumber],
                    ['Prev Hash Link', b.checks.previousHash],
                    ['Merkle Root', b.checks.merkleRoot],
                    ['Block Hash', b.checks.blockHash],
                    ['PoW Target', b.checks.powDifficulty],
                    ['Tx Signatures', b.checks.signatures],
                  ].map(([label, ok]) => (
                    <div key={String(label)} className="flex items-center gap-1.5">
                      {ok ? (
                        <CheckCircle2 className="h-3.5 w-3.5 text-emerald-400 shrink-0" />
                      ) : (
                        <XCircle className="h-3.5 w-3.5 text-rose-400 shrink-0" />
                      )}
                      <span className="truncate">{label}</span>
                    </div>
                  ))}
                </div>
              </div>
            ))}
          </div>
        </section>
      )}

      <BlockDrawer
        block={selectedBlock}
        onClose={() => setSelectedBlock(null)}
      />
    </div>
  );
}
