import { useEffect, useMemo, useState, type FormEvent } from 'react';
import {
  QrCode,
  Search,
  Ticket as TicketIcon,
  Plus,
  ShieldCheck,
  ShieldAlert,
} from 'lucide-react';
import type { EventItem, Ticket, Wallet } from '../api/client';
import { api } from '../api/client';
import { QrModal } from '../components/QrModal';

interface TicketsPageProps {
  tickets: Ticket[];
  wallets: Wallet[];
  events: EventItem[];
  onRefresh: () => Promise<void>;
  onNotify: (type: 'success' | 'error' | 'info', message: string) => void;
}

export function TicketsPage({
  tickets,
  wallets,
  events,
  onRefresh,
  onNotify,
}: TicketsPageProps) {
  const organizers = wallets.filter((w) => w.isPoAOrganizer);

  const [organizerId, setOrganizerId] = useState('');
  const [buyerId, setBuyerId] = useState('');
  const [eventId, setEventId] = useState<string>('');
  const [fee, setFee] = useState('10');
  const [submitting, setSubmitting] = useState(false);

  const [query, setQuery] = useState('');
  const [stateFilter, setStateFilter] = useState<'ALL' | 'VALID' | 'USED'>('ALL');
  const [qrTicket, setQrTicket] = useState<Ticket | null>(null);

  useEffect(() => {
    if (!organizerId && organizers.length > 0) {
      setOrganizerId(organizers[0].walletId);
    }
    if (!buyerId && wallets.length > 0) {
      const nonOrg = wallets.find((w) => !w.isPoAOrganizer) ?? wallets[0];
      setBuyerId(nonOrg.walletId);
    }
    if (!eventId && events.length > 0) {
      setEventId(String(events[0].eventId));
    }
  }, [organizers, wallets, events, organizerId, buyerId, eventId]);

  const filtered = useMemo(() => {
    const q = query.trim().toLowerCase();
    return tickets.filter((t) => {
      if (stateFilter !== 'ALL' && t.state !== stateFilter) return false;
      if (!q) return true;
      return (
        String(t.ticketId).includes(q) ||
        t.ownerId.toLowerCase().includes(q) ||
        t.qrPassSeal.toLowerCase().includes(q) ||
        String(t.eventId).includes(q)
      );
    });
  }, [tickets, query, stateFilter]);

  const handleMint = async (e: FormEvent) => {
    e.preventDefault();
    if (!organizerId || !buyerId || !eventId) {
      onNotify(
        'error',
        'Select organizer, buyer wallet, and event before issuing a ticket.'
      );
      return;
    }

    setSubmitting(true);
    try {
      const res = await api.mintTicket({
        organizerId,
        buyerId,
        eventId: Number(eventId),
        fee: Number(fee),
      });
      await onRefresh();
      onNotify(
        'success',
        `Queued ${res.transaction.transactionId} (Ticket #${res.transaction.ticketId}) in Mempool. Mine a block to confirm!`
      );
    } catch (err) {
      onNotify(
        'error',
        err instanceof Error ? err.message : 'Failed to issue ticket'
      );
    } finally {
      setSubmitting(false);
    }
  };

  return (
    <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
      {/* Issue / Mint Ticket Form */}
      <div className="rounded-2xl bg-slate-900/70 border border-slate-800 p-5 h-fit">
        <div className="flex items-center gap-2.5 mb-4">
          <Plus className="h-5 w-5 text-cyan-400" />
          <h2 className="text-base font-semibold text-slate-100">
            Issue / Purchase Ticket
          </h2>
        </div>

        <form onSubmit={handleMint} className="space-y-4">
          <div>
            <label className="block text-xs font-medium text-slate-400 mb-1">
              Organizer Wallet (PoA)
            </label>
            <select
              value={organizerId}
              onChange={(e) => setOrganizerId(e.target.value)}
              className="w-full rounded-xl bg-slate-950 border border-slate-800 px-3.5 py-2 text-sm font-mono text-slate-100 focus:border-cyan-500 focus:outline-none"
              required
            >
              {organizers.length === 0 ? (
                <option value="">No PoA organizers</option>
              ) : (
                organizers.map((w) => (
                  <option key={w.walletId} value={w.walletId}>
                    {w.walletId} ({w.ownerName.replace(/_/g, ' ')})
                  </option>
                ))
              )}
            </select>
          </div>

          <div>
            <label className="block text-xs font-medium text-slate-400 mb-1">
              Buyer Wallet
            </label>
            <select
              value={buyerId}
              onChange={(e) => setBuyerId(e.target.value)}
              className="w-full rounded-xl bg-slate-950 border border-slate-800 px-3.5 py-2 text-sm font-mono text-slate-100 focus:border-cyan-500 focus:outline-none"
              required
            >
              {wallets.length === 0 ? (
                <option value="">No wallets available</option>
              ) : (
                wallets.map((w) => (
                  <option key={w.walletId} value={w.walletId}>
                    {w.walletId} ({w.balance} PKR)
                  </option>
                ))
              )}
            </select>
          </div>

          <div>
            <label className="block text-xs font-medium text-slate-400 mb-1">
              Event
            </label>
            <select
              value={eventId}
              onChange={(e) => setEventId(e.target.value)}
              className="w-full rounded-xl bg-slate-950 border border-slate-800 px-3.5 py-2 text-sm font-mono text-slate-100 focus:border-cyan-500 focus:outline-none"
              required
            >
              {events.length === 0 ? (
                <option value="">No events available</option>
              ) : (
                events.map((ev) => (
                  <option key={ev.eventId} value={ev.eventId}>
                    #{ev.eventId} {ev.eventName.replace(/_/g, ' ')} (
                    {ev.basePrice} PKR)
                  </option>
                ))
              )}
            </select>
          </div>

          <div>
            <label className="block text-xs font-medium text-slate-400 mb-1">
              Miner Fee (PKR)
            </label>
            <input
              type="number"
              min="0"
              step="any"
              value={fee}
              onChange={(e) => setFee(e.target.value)}
              className="w-full rounded-xl bg-slate-950 border border-slate-800 px-3.5 py-2 text-sm font-mono text-slate-100 focus:border-cyan-500 focus:outline-none"
              required
            />
          </div>

          <button
            type="submit"
            disabled={
              submitting || organizers.length === 0 || events.length === 0
            }
            className="w-full rounded-xl bg-cyan-500 hover:bg-cyan-400 disabled:opacity-50 py-2.5 text-sm font-semibold text-slate-950 transition-colors"
          >
            {submitting ? 'Submitting...' : 'Queue Ticket Mint'}
          </button>
        </form>
      </div>

      {/* Tickets Table */}
      <div className="lg:col-span-2 rounded-2xl bg-slate-900/70 border border-slate-800 p-5">
        <div className="flex flex-wrap items-center justify-between gap-3 mb-4">
          <div className="flex items-center gap-2.5">
            <TicketIcon className="h-5 w-5 text-violet-400" />
            <h2 className="text-base font-semibold text-slate-100">
              Issued Tickets ({tickets.length})
            </h2>
          </div>

          <div className="flex flex-wrap items-center gap-2">
            <div className="relative">
              <Search className="h-4 w-4 text-slate-500 absolute left-3 top-1/2 -translate-y-1/2" />
              <input
                type="text"
                value={query}
                onChange={(e) => setQuery(e.target.value)}
                placeholder="Search ID, owner, seal..."
                className="rounded-lg bg-slate-950 border border-slate-800 pl-9 pr-3 py-1.5 text-xs text-slate-100 focus:border-cyan-500 focus:outline-none"
              />
            </div>

            <select
              value={stateFilter}
              onChange={(e) =>
                setStateFilter(e.target.value as 'ALL' | 'VALID' | 'USED')
              }
              className="rounded-lg bg-slate-950 border border-slate-800 px-2.5 py-1.5 text-xs font-mono text-slate-200 focus:border-cyan-500 focus:outline-none"
            >
              <option value="ALL">All States</option>
              <option value="VALID">VALID</option>
              <option value="USED">USED</option>
            </select>
          </div>
        </div>

        {filtered.length === 0 ? (
          <div className="rounded-xl border border-dashed border-slate-800 p-8 text-center text-sm text-slate-400">
            {tickets.length === 0
              ? 'No tickets minted yet. Issue a ticket and mine a block to mint it.'
              : 'No tickets match your current filter.'}
          </div>
        ) : (
          <div className="overflow-x-auto">
            <table className="w-full text-left text-xs">
              <thead>
                <tr className="border-b border-slate-800 text-slate-400 font-mono">
                  <th className="py-2.5 px-2">Ticket</th>
                  <th className="py-2.5 px-2">Event</th>
                  <th className="py-2.5 px-2">Owner</th>
                  <th className="py-2.5 px-2">Price</th>
                  <th className="py-2.5 px-2">Status</th>
                  <th className="py-2.5 px-2">QR Seal</th>
                  <th className="py-2.5 px-2 text-right">Pass</th>
                </tr>
              </thead>
              <tbody className="divide-y divide-slate-800/70">
                {filtered.map((t) => {
                  const isValid = t.state === 'VALID';
                  return (
                    <tr
                      key={t.ticketId}
                      className="hover:bg-slate-950/50 transition-colors"
                    >
                      <td className="py-3 px-2 font-mono font-semibold text-cyan-300">
                        #{t.ticketId}
                      </td>
                      <td className="py-3 px-2 font-mono text-slate-300">
                        #{t.eventId}
                      </td>
                      <td className="py-3 px-2 font-mono text-slate-200">
                        {t.ownerId}
                      </td>
                      <td className="py-3 px-2 font-mono text-slate-300">
                        {t.originalPrice} PKR
                      </td>
                      <td className="py-3 px-2">
                        <span
                          className={`inline-flex items-center gap-1 rounded-full px-2 py-0.5 text-[11px] font-mono font-semibold ${
                            isValid
                              ? 'bg-emerald-500/15 text-emerald-300 border border-emerald-500/30'
                              : 'bg-rose-500/15 text-rose-300 border border-rose-500/30'
                          }`}
                        >
                          {isValid ? (
                            <ShieldCheck className="h-3 w-3" />
                          ) : (
                            <ShieldAlert className="h-3 w-3" />
                          )}
                          {t.state}
                        </span>
                      </td>
                      <td className="py-3 px-2 font-mono text-amber-300">
                        {t.qrPassSeal}
                      </td>
                      <td className="py-3 px-2 text-right">
                        <button
                          type="button"
                          onClick={() => setQrTicket(t)}
                          className="inline-flex items-center gap-1 rounded-lg bg-slate-800 hover:bg-slate-700 px-2.5 py-1 text-xs font-medium text-slate-100 transition-colors"
                        >
                          <QrCode className="h-3.5 w-3.5 text-cyan-400" />
                          QR
                        </button>
                      </td>
                    </tr>
                  );
                })}
              </tbody>
            </table>
          </div>
        )}
      </div>

      <QrModal ticket={qrTicket} onClose={() => setQrTicket(null)} />
    </div>
  );
}
