import { X, Hash, Clock, Cpu, Layers, ArrowRight } from 'lucide-react';
import type { Block } from '../api/client';

interface BlockDrawerProps {
  block: Block | null;
  onClose: () => void;
}

export function BlockDrawer({ block, onClose }: BlockDrawerProps) {
  if (!block) return null;

  const formattedTime = new Date(block.timestamp * 1000).toLocaleString();

  return (
    <div className="fixed inset-0 z-40 flex justify-end bg-black/60 backdrop-blur-xs">
      <div className="relative w-full max-w-xl bg-slate-950 border-l border-slate-800 h-full overflow-y-auto p-6 shadow-2xl">
        <div className="flex items-center justify-between pb-4 border-b border-slate-800">
          <div className="flex items-center gap-3">
            <span className="inline-flex h-9 w-9 items-center justify-center rounded-lg bg-cyan-500/15 text-cyan-400 border border-cyan-500/30 font-mono font-bold">
              #{block.index}
            </span>
            <div>
              <h2 className="text-lg font-semibold text-slate-100">
                {block.index === 0 ? 'Genesis Block' : `Block #${block.index}`}
              </h2>
              <p className="text-xs text-slate-400 font-mono">{formattedTime}</p>
            </div>
          </div>
          <button
            onClick={onClose}
            className="rounded-lg p-2 text-slate-400 hover:bg-slate-800 hover:text-slate-100 transition-colors"
            aria-label="Close drawer"
          >
            <X className="h-5 w-5" />
          </button>
        </div>

        <div className="mt-5 space-y-4">
          <div className="grid grid-cols-3 gap-3">
            <div className="rounded-xl bg-slate-900/80 border border-slate-800 p-3">
              <div className="flex items-center gap-1.5 text-xs text-slate-400">
                <Cpu className="h-3.5 w-3.5 text-amber-400" />
                Nonce
              </div>
              <div className="mt-1 font-mono text-sm font-semibold text-amber-300">
                {block.nonce}
              </div>
            </div>
            <div className="rounded-xl bg-slate-900/80 border border-slate-800 p-3">
              <div className="flex items-center gap-1.5 text-xs text-slate-400">
                <Layers className="h-3.5 w-3.5 text-cyan-400" />
                Difficulty
              </div>
              <div className="mt-1 font-mono text-sm font-semibold text-cyan-300">
                {block.difficulty} zeros
              </div>
            </div>
            <div className="rounded-xl bg-slate-900/80 border border-slate-800 p-3">
              <div className="flex items-center gap-1.5 text-xs text-slate-400">
                <Clock className="h-3.5 w-3.5 text-emerald-400" />
                Unix Time
              </div>
              <div className="mt-1 font-mono text-sm font-semibold text-slate-200">
                {block.timestamp}
              </div>
            </div>
          </div>

          <div className="space-y-3 rounded-xl bg-slate-900/60 border border-slate-800 p-4">
            <div>
              <div className="flex items-center gap-1.5 text-xs uppercase tracking-wider text-slate-400">
                <Hash className="h-3.5 w-3.5 text-emerald-400" />
                Current Block Hash (64-bit ARX)
              </div>
              <p className="mt-1 font-mono text-sm text-emerald-300 break-all">
                {block.hash}
              </p>
            </div>
            <div className="pt-2 border-t border-slate-800/80">
              <div className="text-xs uppercase tracking-wider text-slate-400">
                Previous Block Hash
              </div>
              <p className="mt-1 font-mono text-sm text-slate-300 break-all">
                {block.prevHash}
              </p>
            </div>
            <div className="pt-2 border-t border-slate-800/80">
              <div className="text-xs uppercase tracking-wider text-slate-400">
                Merkle Root
              </div>
              <p className="mt-1 font-mono text-sm text-amber-300 break-all">
                {block.merkleRoot}
              </p>
            </div>
          </div>

          <div>
            <h3 className="text-sm font-semibold text-slate-200 mb-3">
              Transactions ({block.transactions.length})
            </h3>
            <div className="space-y-2.5">
              {block.transactions.map((tx) => (
                <div
                  key={tx.transactionId}
                  className="rounded-xl bg-slate-900/80 border border-slate-800 p-3.5 space-y-2"
                >
                  <div className="flex items-center justify-between gap-2">
                    <span className="font-mono text-xs font-semibold text-cyan-300">
                      {tx.transactionId}
                    </span>
                    <div className="flex items-center gap-2">
                      <span className="rounded-md bg-slate-800 px-2 py-0.5 text-[11px] font-mono font-semibold text-slate-200">
                        {tx.type}
                      </span>
                      <span className="rounded-md bg-emerald-500/15 border border-emerald-500/30 px-2 py-0.5 text-[11px] font-mono text-emerald-300">
                        {tx.status}
                      </span>
                    </div>
                  </div>
                  <div className="flex items-center gap-2 text-xs text-slate-300 font-mono">
                    <span className="text-slate-200">{tx.sender}</span>
                    <ArrowRight className="h-3.5 w-3.5 text-slate-500" />
                    <span className="text-cyan-300">{tx.receiver}</span>
                  </div>
                  <div className="flex flex-wrap gap-x-4 gap-y-1 text-xs text-slate-400 font-mono">
                    <span>Amount: {tx.amount} PKR</span>
                    <span>Fee: {tx.fee} PKR</span>
                    {tx.ticketId > 0 && <span>Ticket #{tx.ticketId}</span>}
                    {tx.eventId > 0 && <span>Event #{tx.eventId}</span>}
                  </div>
                  <div className="text-[11px] text-slate-500 font-mono truncate">
                    Sig: {tx.signature}
                  </div>
                </div>
              ))}
            </div>
          </div>
        </div>
      </div>
    </div>
  );
}
