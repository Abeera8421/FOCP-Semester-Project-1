import { useEffect, useState, type FormEvent } from 'react';
import { Calendar, Plus, Ticket as TicketIcon } from 'lucide-react';
import type { EventItem, Wallet } from '../api/client';
import { api } from '../api/client';

interface EventsPageProps {
  events: EventItem[];
  wallets: Wallet[];
  onRefresh: () => Promise<void>;
  onNotify: (type: 'success' | 'error' | 'info', message: string) => void;
}

export function EventsPage({
  events,
  wallets,
  onRefresh,
  onNotify,
}: EventsPageProps) {
  const organizers = wallets.filter((w) => w.isPoAOrganizer);
  const [organizerId, setOrganizerId] = useState('');
  const [eventName, setEventName] = useState('');
  const [basePrice, setBasePrice] = useState('1000');
  const [totalSupply, setTotalSupply] = useState('50');
  const [submitting, setSubmitting] = useState(false);

  useEffect(() => {
    if (!organizerId && organizers.length > 0) {
      setOrganizerId(organizers[0].walletId);
    }
  }, [organizers, organizerId]);

  const handleCreate = async (e: FormEvent) => {
    e.preventDefault();
    if (!organizerId) {
      onNotify(
        'error',
        'Select an approved PoA Organizer wallet to create an event.'
      );
      return;
    }

    setSubmitting(true);
    try {
      const res = await api.createEvent({
        organizerId,
        eventName: eventName.trim(),
        basePrice: Number(basePrice),
        totalSupply: Number(totalSupply),
      });
      await onRefresh();
      setEventName('');
      onNotify(
        'success',
        `Event #${res.event.eventId} ('${res.event.eventName.replace(/_/g, ' ')}') created.`
      );
    } catch (err) {
      onNotify(
        'error',
        err instanceof Error ? err.message : 'Failed to create event'
      );
    } finally {
      setSubmitting(false);
    }
  };

  return (
    <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
      {/* Create Event Form */}
      <div className="rounded-2xl bg-slate-900/70 border border-slate-800 p-5 h-fit">
        <div className="flex items-center gap-2.5 mb-4">
          <Plus className="h-5 w-5 text-cyan-400" />
          <h2 className="text-base font-semibold text-slate-100">
            Create Event (PoA)
          </h2>
        </div>

        <form onSubmit={handleCreate} className="space-y-4">
          <div>
            <label className="block text-xs font-medium text-slate-400 mb-1">
              PoA Organizer Wallet
            </label>
            <select
              value={organizerId}
              onChange={(e) => setOrganizerId(e.target.value)}
              className="w-full rounded-xl bg-slate-950 border border-slate-800 px-3.5 py-2 text-sm font-mono text-slate-100 focus:border-cyan-500 focus:outline-none"
              required
            >
              {organizers.length === 0 ? (
                <option value="">No PoA organizer wallets</option>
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
              Event Name
            </label>
            <input
              type="text"
              value={eventName}
              onChange={(e) => setEventName(e.target.value)}
              placeholder="e.g. NUST_Olympiad_2026"
              className="w-full rounded-xl bg-slate-950 border border-slate-800 px-3.5 py-2 text-sm text-slate-100 focus:border-cyan-500 focus:outline-none"
              required
            />
          </div>

          <div className="grid grid-cols-2 gap-3">
            <div>
              <label className="block text-xs font-medium text-slate-400 mb-1">
                Face Price (PKR)
              </label>
              <input
                type="number"
                min="1"
                step="any"
                value={basePrice}
                onChange={(e) => setBasePrice(e.target.value)}
                className="w-full rounded-xl bg-slate-950 border border-slate-800 px-3.5 py-2 text-sm font-mono text-slate-100 focus:border-cyan-500 focus:outline-none"
                required
              />
            </div>

            <div>
              <label className="block text-xs font-medium text-slate-400 mb-1">
                Total Seats
              </label>
              <input
                type="number"
                min="1"
                step="1"
                value={totalSupply}
                onChange={(e) => setTotalSupply(e.target.value)}
                className="w-full rounded-xl bg-slate-950 border border-slate-800 px-3.5 py-2 text-sm font-mono text-slate-100 focus:border-cyan-500 focus:outline-none"
                required
              />
            </div>
          </div>

          <button
            type="submit"
            disabled={submitting || organizers.length === 0}
            className="w-full rounded-xl bg-cyan-500 hover:bg-cyan-400 disabled:opacity-50 py-2.5 text-sm font-semibold text-slate-950 transition-colors"
          >
            {submitting ? 'Creating...' : 'Publish Official Event'}
          </button>
        </form>
      </div>

      {/* Events Grid */}
      <div className="lg:col-span-2 rounded-2xl bg-slate-900/70 border border-slate-800 p-5">
        <div className="flex items-center gap-2.5 mb-4">
          <Calendar className="h-5 w-5 text-cyan-400" />
          <h2 className="text-base font-semibold text-slate-100">
            Live Events ({events.length})
          </h2>
        </div>

        {events.length === 0 ? (
          <div className="rounded-xl border border-dashed border-slate-800 p-8 text-center text-sm text-slate-400">
            No events published yet. Create an approved PoA Organizer wallet
            first, then publish an event.
          </div>
        ) : (
          <div className="grid grid-cols-1 md:grid-cols-2 gap-4">
            {events.map((ev) => {
              const pct =
                ev.totalSupply > 0
                  ? Math.min(100, Math.round((ev.mintedCount / ev.totalSupply) * 100))
                  : 0;
              return (
                <div
                  key={ev.eventId}
                  className="rounded-xl bg-slate-950/80 border border-slate-800 p-4 space-y-3"
                >
                  <div className="flex items-start justify-between gap-2">
                    <div>
                      <span className="text-[11px] font-mono text-cyan-400">
                        EVENT #{ev.eventId}
                      </span>
                      <h3 className="text-base font-semibold text-slate-100">
                        {ev.eventName.replace(/_/g, ' ')}
                      </h3>
                    </div>
                    <span className="rounded-lg bg-emerald-500/15 border border-emerald-500/30 px-2.5 py-1 font-mono text-xs font-semibold text-emerald-300">
                      {ev.basePrice} PKR
                    </span>
                  </div>

                  <div className="text-xs text-slate-400 font-mono">
                    Organizer: <span className="text-slate-200">{ev.organizerId}</span>
                  </div>

                  <div>
                    <div className="flex justify-between text-xs mb-1">
                      <span className="text-slate-400 flex items-center gap-1">
                        <TicketIcon className="h-3.5 w-3.5" />
                        Minted Supply
                      </span>
                      <span className="font-mono text-slate-200">
                        {ev.mintedCount} / {ev.totalSupply} ({pct}%)
                      </span>
                    </div>
                    <div className="h-2 rounded-full bg-slate-800 overflow-hidden">
                      <div
                        className="h-full bg-cyan-400 rounded-full transition-all"
                        style={{ width: `${pct}%` }}
                      />
                    </div>
                  </div>
                </div>
              );
            })}
          </div>
        )}
      </div>
    </div>
  );
}
