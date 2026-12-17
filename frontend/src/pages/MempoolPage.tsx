import { useEffect, useRef, useState, type FormEvent } from 'react';
import gsap from 'gsap';
import {
  ArrowRight,
  Clock,
  Pickaxe,
  Plus,
  Send,
} from 'lucide-react';
import type { EventItem, Ticket, Transaction, Wallet } from '../api/client';
import { api } from '../api/client';

interface MempoolPageProps {
  mempool: Transaction[];
  wallets: Wallet[];
  events: EventItem[];
  tickets: Ticket[];
  onRefresh: () => Promise<void>;
  onNotify: (type: 'success' | 'error' | 'info', message: string) => void;
}

export function MempoolPage({
  mempool,
  wallets,
  events,
  tickets,
  onRefresh,
  onNotify,
}: MempoolPageProps) {
  const queueRef = useRef<HTMLDivElement>(null);

  const [txType, setTxType] = useState<'MINT' | 'RESALE' | 'CHECKIN'>('MINT');
  const [sender, setSender] = useState('');
  const [receiver, setReceiver] = useState('');
  const [eventId, setEventId] = useState('');
  const [ticketId, setTicketId] = useState('');
  const [amount, setAmount] = useState('1000');
  const [fee, setFee] = useState('10');
  const [minerId, setMinerId] = useState('');
  const [submitting, setSubmitting] = useState(false);
  const [mining, setMining] = useState(false);

  useEffect(() => {
    if (!sender && wallets.length > 0) setSender(wallets[0].walletId);
    if (!receiver && wallets.length > 1) setReceiver(wallets[1].walletId);
    else if (!receiver && wallets.length > 0) setReceiver(wallets[0].walletId);
    if (!minerId && wallets.length > 0) setMinerId(wallets[0].walletId);
    if (!eventId && events.length > 0) setEventId(String(events[0].eventId));
    if (!ticketId && tickets.length > 0) setTicketId(String(tickets[0].ticketId));
  }, [wallets, events, tickets, sender, receiver, minerId, eventId, ticketId]);

  useEffect(() => {
    const ctx = gsap.context(() => {
      gsap.from('.mempool-item', {
        y: 12,
        opacity: 0,
        duration: 0.35,
        stagger: 0.05,
        ease: 'power2.out',
        clearProps: 'transform,opacity',
      });
    }, queueRef);
    return () => ctx.revert();
  }, [mempool.length]);

  const handleCreateTx = async (e: FormEvent) => {
    e.preventDefault();
    setSubmitting(true);
    try {
      const res = await api.createTransaction({
        type: txType,
        sender,
        receiver: txType === 'CHECKIN' ? 'VENUE_GATE' : receiver,
        eventId: txType === 'MINT' ? Number(eventId) : 0,
        ticketId: txType === 'MINT' ? 0 : Number(ticketId),
        amount: txType === 'RESALE' ? Number(amount) : 0,
        fee: Number(fee),
      });
      await onRefresh();
      onNotify(
        'success',
        `Transaction ${res.transaction.transactionId} (${res.transaction.type}) added to Mempool.`
      );
    } catch (err) {
      onNotify(
        'error',
        err instanceof Error ? err.message : 'Transaction rejected'
      );
    } finally {
      setSubmitting(false);
    }
  };

  const handleMinePending = async () => {
    const activeMiner = minerId || wallets[0]?.walletId;
    if (!activeMiner) {
      onNotify('error', 'No wallet available to act as miner.');
      return;
    }

    setMining(true);
    try {
      // Animate removal of queued mempool cards before refreshing
      if (queueRef.current) {
        const items = queueRef.current.querySelectorAll('.mempool-item');
        if (items.length > 0) {
          await gsap.to(items, {
            x: 30,
            opacity: 0,
            duration: 0.25,
            stagger: 0.04,
            ease: 'power2.in',
          });
        }
      }
      const res = await api.mineBlock(activeMiner);
      await onRefresh();
      onNotify(
        'success',
        `Mined Block #${res.block.index} packing ${res.packedTransactions} transaction(s)!`
      );
    } catch (err) {
      onNotify('error', err instanceof Error ? err.message : 'Mining failed');
    } finally {
      setMining(false);
    }
  };

  return (
    <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
      {/* Submit Transaction Form */}
      <div className="rounded-2xl bg-slate-900/70 border border-slate-800 p-5 h-fit">
        <div className="flex items-center gap-2.5 mb-4">
          <Plus className="h-5 w-5 text-cyan-400" />
          <h2 className="text-base font-semibold text-slate-100">
            Submit Transaction
          </h2>
        </div>

        <form onSubmit={handleCreateTx} className="space-y-4">
          <div>
            <label className="block text-xs font-medium text-slate-400 mb-1">
              Action Type
            </label>
            <div className="grid grid-cols-3 gap-1.5">
              {(['MINT', 'RESALE', 'CHECKIN'] as const).map((t) => (
                <button
                  key={t}
                  type="button"
                  onClick={() => setTxType(t)}
                  className={`rounded-lg py-2 text-xs font-mono font-semibold border transition-colors ${
                    txType === t
                      ? 'bg-cyan-500/20 border-cyan-400 text-cyan-200'
                      : 'bg-slate-950 border-slate-800 text-slate-400 hover:text-slate-200'
                  }`}
                >
                  {t}
                </button>
              ))}
            </div>
          </div>

          <div>
            <label className="block text-xs font-medium text-slate-400 mb-1">
              {txType === 'MINT'
                ? 'Organizer Wallet (Sender)'
                : 'Owner Wallet (Sender)'}
            </label>
            <select
              value={sender}
              onChange={(e) => setSender(e.target.value)}
              className="w-full rounded-xl bg-slate-950 border border-slate-800 px-3.5 py-2 text-sm font-mono text-slate-100 focus:border-cyan-500 focus:outline-none"
              required
            >
              {wallets.map((w) => (
                <option key={w.walletId} value={w.walletId}>
                  {w.walletId} ({w.ownerName.replace(/_/g, ' ')})
                </option>
              ))}
            </select>
          </div>

          {txType !== 'CHECKIN' && (
            <div>
              <label className="block text-xs font-medium text-slate-400 mb-1">
                Buyer Wallet (Receiver)
              </label>
              <select
                value={receiver}
                onChange={(e) => setReceiver(e.target.value)}
                className="w-full rounded-xl bg-slate-950 border border-slate-800 px-3.5 py-2 text-sm font-mono text-slate-100 focus:border-cyan-500 focus:outline-none"
                required
              >
                {wallets.map((w) => (
                  <option key={w.walletId} value={w.walletId}>
                    {w.walletId} ({w.balance} PKR)
                  </option>
                ))}
              </select>
            </div>
          )}

          {txType === 'MINT' ? (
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
                {events.map((ev) => (
                  <option key={ev.eventId} value={ev.eventId}>
                    #{ev.eventId} {ev.eventName.replace(/_/g, ' ')} (
                    {ev.basePrice} PKR)
                  </option>
                ))}
              </select>
            </div>
          ) : (
            <div>
              <label className="block text-xs font-medium text-slate-400 mb-1">
                Ticket
              </label>
              <select
                value={ticketId}
                onChange={(e) => setTicketId(e.target.value)}
                className="w-full rounded-xl bg-slate-950 border border-slate-800 px-3.5 py-2 text-sm font-mono text-slate-100 focus:border-cyan-500 focus:outline-none"
                required
              >
                {tickets.length === 0 ? (
                  <option value="">No tickets minted yet</option>
                ) : (
                  tickets.map((t) => (
                    <option key={t.ticketId} value={t.ticketId}>
                      #{t.ticketId} (Owner: {t.ownerId} | {t.state})
                    </option>
                  ))
                )}
              </select>
            </div>
          )}

          {txType === 'RESALE' && (
            <div>
              <label className="block text-xs font-medium text-slate-400 mb-1">
                Resale Price (PKR — Max 1.2x Face Value)
              </label>
              <input
                type="number"
                min="0"
                step="any"
                value={amount}
                onChange={(e) => setAmount(e.target.value)}
                className="w-full rounded-xl bg-slate-950 border border-slate-800 px-3.5 py-2 text-sm font-mono text-slate-100 focus:border-cyan-500 focus:outline-none"
                required
              />
            </div>
          )}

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
            disabled={submitting || wallets.length === 0}
            className="w-full inline-flex items-center justify-center gap-2 rounded-xl bg-cyan-500 hover:bg-cyan-400 disabled:opacity-50 py-2.5 text-sm font-semibold text-slate-950 transition-colors"
          >
            <Send className="h-4 w-4" />
            {submitting ? 'Validating...' : 'Submit to Mempool'}
          </button>
        </form>
      </div>

      {/* Live Mempool Queue */}
      <div
        ref={queueRef}
        className="lg:col-span-2 rounded-2xl bg-slate-900/70 border border-slate-800 p-5"
      >
        <div className="flex flex-wrap items-center justify-between gap-3 mb-4">
          <div className="flex items-center gap-2.5">
            <Clock className="h-5 w-5 text-amber-400" />
            <h2 className="text-base font-semibold text-slate-100">
              Pending Mempool ({mempool.length})
            </h2>
          </div>

          {mempool.length > 0 && (
            <div className="flex items-center gap-2">
              <select
                value={minerId}
                onChange={(e) => setMinerId(e.target.value)}
                className="rounded-lg bg-slate-950 border border-slate-700 px-2.5 py-1.5 text-xs font-mono text-slate-100"
              >
                {wallets.map((w) => (
                  <option key={w.walletId} value={w.walletId}>
                    Miner: {w.walletId}
                  </option>
                ))}
              </select>
              <button
                type="button"
                onClick={handleMinePending}
                disabled={mining}
                className="inline-flex items-center gap-2 rounded-xl bg-amber-400 hover:bg-amber-300 disabled:opacity-50 px-3.5 py-2 text-xs font-semibold text-slate-950 transition-colors"
              >
                <Pickaxe className={`h-4 w-4 ${mining ? 'animate-spin' : ''}`} />
                {mining ? 'Mining...' : 'Mine Pending Transactions'}
              </button>
            </div>
          )}
        </div>

        {mempool.length === 0 ? (
          <div className="rounded-xl border border-dashed border-slate-800 p-10 text-center text-sm text-slate-400">
            Mempool is empty. Submit a Mint, Resale, or Gate Check-In
            transaction to queue it for the next block.
          </div>
        ) : (
          <div className="space-y-2.5">
            {mempool.map((tx) => (
              <div
                key={tx.transactionId}
                className="mempool-item rounded-xl bg-slate-950/80 border border-amber-500/30 p-4 flex flex-wrap items-center justify-between gap-3"
              >
                <div className="space-y-1">
                  <div className="flex items-center gap-2">
                    <span className="font-mono text-xs font-bold text-amber-300">
                      {tx.transactionId}
                    </span>
                    <span className="rounded-md bg-slate-800 px-2 py-0.5 text-[11px] font-mono text-slate-200">
                      {tx.type}
                    </span>
                    <span className="rounded-full bg-amber-500/15 border border-amber-500/30 px-2 py-0.5 text-[10px] font-mono text-amber-300">
                      PENDING
                    </span>
                  </div>
                  <div className="flex items-center gap-2 text-xs font-mono text-slate-300">
                    <span>{tx.sender}</span>
                    <ArrowRight className="h-3.5 w-3.5 text-slate-500" />
                    <span className="text-cyan-300">{tx.receiver}</span>
                    {tx.ticketId > 0 && (
                      <span className="text-slate-400">
                        | Ticket #{tx.ticketId}
                      </span>
                    )}
                  </div>
                </div>

                <div className="text-right font-mono text-xs">
                  <div className="text-slate-200 font-semibold">
                    {tx.amount} PKR
                  </div>
                  <div className="text-emerald-400">Fee: {tx.fee} PKR</div>
                </div>
              </div>
            ))}
          </div>
        )}
      </div>
    </div>
  );
}
