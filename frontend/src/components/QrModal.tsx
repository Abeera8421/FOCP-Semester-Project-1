import { X, QrCode, ShieldCheck, ShieldAlert } from 'lucide-react';
import type { Ticket } from '../api/client';

interface QrModalProps {
  ticket: Ticket | null;
  onClose: () => void;
}

export function QrModal({ ticket, onClose }: QrModalProps) {
  if (!ticket) return null;

  const seal = ticket.qrPassSeal || '0000000000000000';
  const isValid = ticket.state === 'VALID';

  return (
    <div className="fixed inset-0 z-50 flex items-center justify-center bg-black/70 backdrop-blur-xs p-4">
      <div className="w-full max-w-md rounded-2xl bg-slate-950 border border-slate-800 p-6 shadow-2xl">
        <div className="flex items-center justify-between pb-3 border-b border-slate-800">
          <div className="flex items-center gap-2.5">
            <QrCode className="h-5 w-5 text-cyan-400" />
            <h3 className="text-base font-semibold text-slate-100">
              Digital Event Pass — Ticket #{ticket.ticketId}
            </h3>
          </div>
          <button
            onClick={onClose}
            className="rounded-lg p-1.5 text-slate-400 hover:bg-slate-800 hover:text-slate-100"
          >
            <X className="h-4 w-4" />
          </button>
        </div>

        <div className="mt-5 flex flex-col items-center">
          <div className="p-4 rounded-xl bg-slate-900 border border-cyan-500/30 shadow-inner">
            <div className="grid grid-cols-8 gap-1">
              {Array.from({ length: 64 }).map((_, idx) => {
                const row = Math.floor(idx / 8);
                const col = idx % 8;
                const ch = seal.charCodeAt((row + col) % seal.length);
                const filled = ch % 2 === 0;
                return (
                  <div
                    key={idx}
                    className={`h-4 w-4 rounded-[2px] ${
                      filled ? 'bg-cyan-400' : 'bg-slate-800/60'
                    }`}
                  />
                );
              })}
            </div>
          </div>

          <div className="mt-5 w-full space-y-2 rounded-xl bg-slate-900/70 border border-slate-800 p-4 text-sm">
            <div className="flex justify-between">
              <span className="text-slate-400">Owner</span>
              <span className="font-mono text-slate-100">{ticket.ownerId}</span>
            </div>
            <div className="flex justify-between">
              <span className="text-slate-400">Event</span>
              <span className="font-mono text-slate-100">#{ticket.eventId}</span>
            </div>
            <div className="flex justify-between">
              <span className="text-slate-400">Face Value</span>
              <span className="font-mono text-slate-100">{ticket.originalPrice} PKR</span>
            </div>
            <div className="flex justify-between items-center">
              <span className="text-slate-400">Gate Status</span>
              <span
                className={`inline-flex items-center gap-1 rounded-full px-2.5 py-0.5 text-xs font-mono font-semibold ${
                  isValid
                    ? 'bg-emerald-500/15 text-emerald-300 border border-emerald-500/30'
                    : 'bg-rose-500/15 text-rose-300 border border-rose-500/30'
                }`}
              >
                {isValid ? (
                  <ShieldCheck className="h-3.5 w-3.5" />
                ) : (
                  <ShieldAlert className="h-3.5 w-3.5" />
                )}
                {ticket.state}
              </span>
            </div>
            <div className="pt-2 border-t border-slate-800">
              <span className="text-xs text-slate-400 block">ARX Security Seal</span>
              <span className="font-mono text-xs text-amber-300 break-all">
                {seal}
              </span>
            </div>
          </div>
        </div>
      </div>
    </div>
  );
}
