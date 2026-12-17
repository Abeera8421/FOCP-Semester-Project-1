import { useCallback, useEffect, useState } from 'react';
import {
  Blocks,
  Calendar,
  Clock,
  RefreshCw,
  ShieldCheck,
  Ticket as TicketIcon,
  Wallet as WalletIcon,
} from 'lucide-react';
import {
  api,
  type Block,
  type EventItem,
  type SystemState,
  type Ticket,
  type Transaction,
  type Wallet,
} from './api/client';
import { ToastContainer, type ToastItem, type ToastType } from './components/Toast';
import { OverviewPage } from './pages/OverviewPage';
import { WalletsPage } from './pages/WalletsPage';
import { EventsPage } from './pages/EventsPage';
import { TicketsPage } from './pages/TicketsPage';
import { MempoolPage } from './pages/MempoolPage';
import { VerifyPage } from './pages/VerifyPage';

type TabId = 'overview' | 'wallets' | 'events' | 'tickets' | 'mempool' | 'verify';

export function App() {
  const [activeTab, setActiveTab] = useState<TabId>('overview');
  const [online, setOnline] = useState<boolean>(false);
  const [loading, setLoading] = useState<boolean>(true);
  const [toasts, setToasts] = useState<ToastItem[]>([]);

  const [state, setState] = useState<SystemState | null>(null);
  const [blocks, setBlocks] = useState<Block[]>([]);
  const [wallets, setWallets] = useState<Wallet[]>([]);
  const [events, setEvents] = useState<EventItem[]>([]);
  const [tickets, setTickets] = useState<Ticket[]>([]);
  const [mempool, setMempool] = useState<Transaction[]>([]);

  const notify = useCallback((type: ToastType, message: string) => {
    const id = Date.now() + Math.floor(Math.random() * 1000);
    setToasts((prev) => [...prev, { id, type, message }]);
    setTimeout(() => {
      setToasts((prev) => prev.filter((t) => t.id !== id));
    }, 4500);
  }, []);

  const dismissToast = useCallback((id: number) => {
    setToasts((prev) => prev.filter((t) => t.id !== id));
  }, []);

  const checkHealth = useCallback(async () => {
    try {
      const res = await api.getHealth();
      setOnline(res.status === 'ok');
    } catch {
      setOnline(false);
    }
  }, []);

  const refreshAll = useCallback(async () => {
    setLoading(true);
    try {
      const [hRes, sRes, cRes, wRes, eRes, tRes, mRes] = await Promise.all([
        api.getHealth(),
        api.getState(),
        api.getChain(),
        api.getWallets(),
        api.getEvents(),
        api.getTickets(),
        api.getMempool(),
      ]);
      setOnline(hRes.status === 'ok');
      setState(sRes);
      setBlocks(cRes.blocks);
      setWallets(wRes.wallets);
      setEvents(eRes.events);
      setTickets(tRes.tickets);
      setMempool(mRes.transactions);
    } catch (err) {
      setOnline(false);
      notify(
        'error',
        err instanceof Error
          ? err.message
          : 'Unable to reach TicketChain backend'
      );
    } finally {
      setLoading(false);
    }
  }, [notify]);

  useEffect(() => {
    void refreshAll();
    const interval = setInterval(() => {
      void checkHealth();
    }, 10000);
    return () => clearInterval(interval);
  }, [refreshAll, checkHealth]);

  const navItems: {
    id: TabId;
    label: string;
    icon: typeof Blocks;
    badge?: number;
  }[] = [
    { id: 'overview', label: 'Overview', icon: Blocks },
    { id: 'wallets', label: 'Wallets', icon: WalletIcon },
    { id: 'events', label: 'Events', icon: Calendar },
    { id: 'tickets', label: 'Tickets', icon: TicketIcon },
    {
      id: 'mempool',
      label: 'Mempool',
      icon: Clock,
      badge: mempool.length > 0 ? mempool.length : undefined,
    },
    { id: 'verify', label: 'Chain Integrity', icon: ShieldCheck },
  ];

  return (
    <div className="min-h-screen bg-slate-950 text-slate-100 flex flex-col">
      {/* Header */}
      <header className="sticky top-0 z-30 border-b border-slate-800/90 bg-slate-950/90 backdrop-blur-md">
        <div className="max-w-7xl mx-auto px-4 sm:px-6 py-3 flex flex-wrap items-center justify-between gap-4">
          <div className="flex items-center gap-3">
            <div className="h-9 w-9 rounded-xl bg-cyan-500/15 border border-cyan-500/30 flex items-center justify-center">
              <Blocks className="h-5 w-5 text-cyan-400" />
            </div>
            <div>
              <div className="flex items-center gap-2">
                <h1 className="text-base font-bold tracking-tight text-slate-100">
                  TicketChain
                </h1>
                <span className="rounded-md bg-slate-800 px-2 py-0.5 text-[10px] font-mono text-cyan-300">
                  64-bit ARX • PoW
                </span>
              </div>
              <p className="text-[11px] text-slate-400">
                NUST SEECS Blockchain Ticketing Ledger
              </p>
            </div>
          </div>

          {/* Navigation */}
          <nav className="flex flex-wrap items-center gap-1">
            {navItems.map((item) => {
              const Icon = item.icon;
              const active = activeTab === item.id;
              return (
                <button
                  key={item.id}
                  type="button"
                  onClick={() => setActiveTab(item.id)}
                  className={`inline-flex items-center gap-1.5 rounded-xl px-3 py-1.5 text-xs font-medium transition-colors ${
                    active
                      ? 'bg-cyan-500/15 text-cyan-300 border border-cyan-500/30'
                      : 'text-slate-400 hover:text-slate-100 hover:bg-slate-900 border border-transparent'
                  }`}
                >
                  <Icon className="h-3.5 w-3.5" />
                  <span>{item.label}</span>
                  {item.badge !== undefined && (
                    <span className="ml-0.5 rounded-full bg-amber-500/20 text-amber-300 px-1.5 py-0.2 font-mono text-[10px] font-bold">
                      {item.badge}
                    </span>
                  )}
                </button>
              );
            })}
          </nav>

          {/* Status & Refresh */}
          <div className="flex items-center gap-2.5">
            <div
              className={`inline-flex items-center gap-2 rounded-full border px-3 py-1 text-xs font-mono ${
                online
                  ? 'border-emerald-500/30 bg-emerald-500/10 text-emerald-300'
                  : 'border-rose-500/30 bg-rose-500/10 text-rose-300'
              }`}
            >
              <span
                className={`h-2 w-2 rounded-full ${
                  online ? 'bg-emerald-400 animate-pulse' : 'bg-rose-400'
                }`}
              />
              {online ? 'API Online' : 'API Offline'}
            </div>

            <button
              type="button"
              onClick={() => void refreshAll()}
              disabled={loading}
              className="rounded-xl bg-slate-900 hover:bg-slate-800 border border-slate-800 p-2 text-slate-300 transition-colors"
              title="Refresh blockchain state"
            >
              <RefreshCw
                className={`h-4 w-4 ${loading ? 'animate-spin' : ''}`}
              />
            </button>
          </div>
        </div>
      </header>

      {/* Main Content */}
      <main className="flex-1 max-w-7xl w-full mx-auto px-4 sm:px-6 py-6">
        {activeTab === 'overview' && (
          <OverviewPage
            state={state}
            blocks={blocks}
            wallets={wallets}
            onRefresh={refreshAll}
            onNotify={notify}
          />
        )}
        {activeTab === 'wallets' && (
          <WalletsPage
            wallets={wallets}
            onRefresh={refreshAll}
            onNotify={notify}
          />
        )}
        {activeTab === 'events' && (
          <EventsPage
            events={events}
            wallets={wallets}
            onRefresh={refreshAll}
            onNotify={notify}
          />
        )}
        {activeTab === 'tickets' && (
          <TicketsPage
            tickets={tickets}
            wallets={wallets}
            events={events}
            onRefresh={refreshAll}
            onNotify={notify}
          />
        )}
        {activeTab === 'mempool' && (
          <MempoolPage
            mempool={mempool}
            wallets={wallets}
            events={events}
            tickets={tickets}
            onRefresh={refreshAll}
            onNotify={notify}
          />
        )}
        {activeTab === 'verify' && <VerifyPage onNotify={notify} />}
      </main>

      <ToastContainer toasts={toasts} onDismiss={dismissToast} />
    </div>
  );
}

export default App;
