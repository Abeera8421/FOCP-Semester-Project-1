import { useState, type FormEvent } from 'react';
import { Copy, Check, Plus, ShieldCheck, User, Wallet as WalletIcon } from 'lucide-react';
import type { Wallet } from '../api/client';
import { api } from '../api/client';

interface WalletsPageProps {
  wallets: Wallet[];
  onRefresh: () => Promise<void>;
  onNotify: (type: 'success' | 'error' | 'info', message: string) => void;
}

export function WalletsPage({ wallets, onRefresh, onNotify }: WalletsPageProps) {
  const [walletId, setWalletId] = useState('');
  const [ownerName, setOwnerName] = useState('');
  const [balance, setBalance] = useState('5000');
  const [isPoAOrganizer, setIsPoAOrganizer] = useState(false);
  const [submitting, setSubmitting] = useState(false);
  const [copiedId, setCopiedId] = useState<string | null>(null);

  const handleCreate = async (e: FormEvent) => {
    e.preventDefault();
    if (!walletId.trim() || !ownerName.trim()) {
      onNotify('error', 'Wallet ID and Owner Name are required.');
      return;
    }

    setSubmitting(true);
    try {
      const res = await api.createWallet({
        walletId: walletId.trim(),
        ownerName: ownerName.trim(),
        balance: Number(balance),
        isPoAOrganizer,
      });
      await onRefresh();
      setWalletId('');
      setOwnerName('');
      setBalance('5000');
      setIsPoAOrganizer(false);
      onNotify('success', `Wallet '${res.wallet.walletId}' created.`);
    } catch (err) {
      onNotify(
        'error',
        err instanceof Error ? err.message : 'Failed to create wallet'
      );
    } finally {
      setSubmitting(false);
    }
  };

  const copyText = async (id: string, text: string) => {
    try {
      await navigator.clipboard.writeText(text);
      setCopiedId(id);
      setTimeout(() => setCopiedId(null), 1500);
    } catch {
      onNotify('error', 'Clipboard copy not permitted.');
    }
  };

  return (
    <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
      {/* Create Wallet Form */}
      <div className="rounded-2xl bg-slate-900/70 border border-slate-800 p-5 h-fit">
        <div className="flex items-center gap-2.5 mb-4">
          <Plus className="h-5 w-5 text-cyan-400" />
          <h2 className="text-base font-semibold text-slate-100">
            Create Wallet
          </h2>
        </div>

        <form onSubmit={handleCreate} className="space-y-4">
          <div>
            <label className="block text-xs font-medium text-slate-400 mb-1">
              Wallet ID
            </label>
            <input
              type="text"
              value={walletId}
              onChange={(e) => setWalletId(e.target.value)}
              placeholder="e.g. W1 or ORG1"
              className="w-full rounded-xl bg-slate-950 border border-slate-800 px-3.5 py-2 text-sm font-mono text-slate-100 focus:border-cyan-500 focus:outline-none"
              required
            />
          </div>

          <div>
            <label className="block text-xs font-medium text-slate-400 mb-1">
              Owner Name
            </label>
            <input
              type="text"
              value={ownerName}
              onChange={(e) => setOwnerName(e.target.value)}
              placeholder="e.g. Abdullah Anwar"
              className="w-full rounded-xl bg-slate-950 border border-slate-800 px-3.5 py-2 text-sm text-slate-100 focus:border-cyan-500 focus:outline-none"
              required
            />
          </div>

          <div>
            <label className="block text-xs font-medium text-slate-400 mb-1">
              Starting Balance (PKR)
            </label>
            <input
              type="number"
              min="0"
              step="any"
              value={balance}
              onChange={(e) => setBalance(e.target.value)}
              className="w-full rounded-xl bg-slate-950 border border-slate-800 px-3.5 py-2 text-sm font-mono text-slate-100 focus:border-cyan-500 focus:outline-none"
              required
            />
          </div>

          <label className="flex items-center gap-3 rounded-xl bg-slate-950/70 border border-slate-800 p-3 cursor-pointer">
            <input
              type="checkbox"
              checked={isPoAOrganizer}
              onChange={(e) => setIsPoAOrganizer(e.target.checked)}
              className="h-4 w-4 rounded border-slate-700 bg-slate-900 text-cyan-500 focus:ring-cyan-500"
            />
            <div>
              <div className="text-sm font-medium text-slate-200">
                Approved PoA Event Organizer
              </div>
              <div className="text-xs text-slate-400">
                Allows creating events and minting official tickets
              </div>
            </div>
          </label>

          <button
            type="submit"
            disabled={submitting}
            className="w-full rounded-xl bg-cyan-500 hover:bg-cyan-400 disabled:opacity-50 py-2.5 text-sm font-semibold text-slate-950 transition-colors"
          >
            {submitting ? 'Creating...' : 'Create Wallet'}
          </button>
        </form>
      </div>

      {/* Wallets List */}
      <div className="lg:col-span-2 rounded-2xl bg-slate-900/70 border border-slate-800 p-5">
        <div className="flex items-center justify-between mb-4">
          <div className="flex items-center gap-2.5">
            <WalletIcon className="h-5 w-5 text-emerald-400" />
            <h2 className="text-base font-semibold text-slate-100">
              Registered Wallets ({wallets.length})
            </h2>
          </div>
        </div>

        {wallets.length === 0 ? (
          <div className="rounded-xl border border-dashed border-slate-800 p-8 text-center text-sm text-slate-400">
            No wallets registered yet. Create a Student or PoA Organizer wallet
            to begin.
          </div>
        ) : (
          <div className="grid grid-cols-1 md:grid-cols-2 gap-3">
            {wallets.map((w) => (
              <div
                key={w.walletId}
                className="rounded-xl bg-slate-950/80 border border-slate-800 p-4 space-y-2.5"
              >
                <div className="flex items-center justify-between gap-2">
                  <div className="flex items-center gap-2">
                    <span className="font-mono text-sm font-bold text-cyan-300">
                      {w.walletId}
                    </span>
                    <button
                      type="button"
                      onClick={() => copyText(`id-${w.walletId}`, w.walletId)}
                      className="text-slate-500 hover:text-slate-200 transition-colors"
                      title="Copy Wallet ID"
                    >
                      {copiedId === `id-${w.walletId}` ? (
                        <Check className="h-3.5 w-3.5 text-emerald-400" />
                      ) : (
                        <Copy className="h-3.5 w-3.5" />
                      )}
                    </button>
                  </div>

                  <span
                    className={`inline-flex items-center gap-1 rounded-full px-2.5 py-0.5 text-[11px] font-mono font-semibold ${
                      w.isPoAOrganizer
                        ? 'bg-amber-500/15 text-amber-300 border border-amber-500/30'
                        : 'bg-slate-800 text-slate-300 border border-slate-700'
                    }`}
                  >
                    {w.isPoAOrganizer ? (
                      <ShieldCheck className="h-3 w-3" />
                    ) : (
                      <User className="h-3 w-3" />
                    )}
                    {w.isPoAOrganizer ? 'PoA Organizer' : 'Student'}
                  </span>
                </div>

                <div className="text-sm text-slate-200 font-medium">
                  {w.ownerName.replace(/_/g, ' ')}
                </div>

                <div className="flex items-center justify-between pt-2 border-t border-slate-800/80 text-xs">
                  <span className="text-slate-400">Balance</span>
                  <span className="font-mono font-bold text-emerald-300 text-sm">
                    {w.balance.toLocaleString()} PKR
                  </span>
                </div>

                <div className="flex items-center justify-between text-[11px] font-mono text-slate-500">
                  <span>PubKey: {w.publicKey}</span>
                  <button
                    type="button"
                    onClick={() =>
                      copyText(`pk-${w.walletId}`, String(w.publicKey))
                    }
                    className="text-slate-500 hover:text-slate-300"
                    title="Copy Public Key"
                  >
                    {copiedId === `pk-${w.walletId}` ? (
                      <Check className="h-3 w-3 text-emerald-400" />
                    ) : (
                      <Copy className="h-3 w-3" />
                    )}
                  </button>
                </div>
              </div>
            ))}
          </div>
        )}
      </div>
    </div>
  );
}
