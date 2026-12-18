export interface HealthResponse {
  status: string;
}

export interface SystemState {
  walletCount: number;
  mempoolCount: number;
  eventCount: number;
  ticketCount: number;
  blockCount: number;
  difficulty: number;
  miningReward: number;
  totalBlocksMined: number;
  totalTxConfirmed: number;
  totalTxRejected: number;
  totalHashAttempts: number;
  totalMiningTime: number;
  totalFeesCollected: number;
}

export interface Transaction {
  transactionId: string;
  type: 'MINT' | 'RESALE' | 'CHECKIN' | 'COINBASE' | string;
  sender: string;
  receiver: string;
  eventId: number;
  ticketId: number;
  amount: number;
  fee: number;
  timestamp: number;
  signature: string;
  status: string;
}

export interface Block {
  index: number;
  timestamp: number;
  hash: string;
  prevHash: string;
  merkleRoot: string;
  nonce: number;
  difficulty: number;
  transactionCount: number;
  transactions: Transaction[];
}

export interface Wallet {
  walletId: string;
  ownerName: string;
  publicKey: number;
  balance: number;
  isPoAOrganizer: boolean;
}

export interface EventItem {
  eventId: number;
  eventName: string;
  basePrice: number;
  totalSupply: number;
  mintedCount: number;
  organizerId: string;
}

export interface Ticket {
  ticketId: number;
  eventId: number;
  ownerId: string;
  originalPrice: number;
  state: 'VALID' | 'USED' | string;
  qrPassSeal: string;
}

export interface MineResponse {
  block: Block;
  packedTransactions: number;
  collectedFees: number;
  attempts: number;
  elapsedSeconds: number;
}

export interface BlockVerifyChecks {
  blockNumber: boolean;
  previousHash: boolean;
  merkleRoot: boolean;
  blockHash: boolean;
  powDifficulty: boolean;
  signatures: boolean;
}

export interface BlockVerifyResult {
  blockNumber: number;
  hash: string;
  valid: boolean;
  checks: BlockVerifyChecks;
  reason: string;
}

export interface VerifyResponse {
  allValid: boolean;
  totalBlocks: number;
  blocks: BlockVerifyResult[];
}

export class ApiError extends Error {
  status: number;
  constructor(status: number, message: string) {
    super(message);
    this.status = status;
  }
}

async function request<T>(path: string, init?: RequestInit): Promise<T> {
  const res = await fetch(path, {
    ...init,
    headers: {
      'Content-Type': 'application/json',
      ...(init?.headers ?? {}),
    },
  });

  const text = await res.text();
  let parsed: Record<string, unknown> = {};
  if (text) {
    try {
      parsed = JSON.parse(text) as Record<string, unknown>;
    } catch {
      throw new ApiError(res.status, text);
    }
  }

  if (!res.ok) {
    const msg =
      typeof parsed.error === 'string'
        ? parsed.error
        : `Request failed with status ${res.status}`;
    throw new ApiError(res.status, msg);
  }

  return parsed as unknown as T;
}

export const api = {
  getHealth: () => request<HealthResponse>('/health'),

  getState: () => request<SystemState>('/api/state'),

  getChain: () =>
    request<{ blockCount: number; blocks: Block[] }>('/api/chain'),

  getWallets: () => request<{ wallets: Wallet[] }>('/api/wallets'),

  createWallet: (payload: {
    walletId: string;
    ownerName: string;
    balance: number;
    isPoAOrganizer: boolean;
  }) =>
    request<{ wallet: Wallet }>('/api/wallets', {
      method: 'POST',
      body: JSON.stringify({
        ...payload,
        ownerName: payload.ownerName.trim().replace(/\s+/g, '_'),
      }),
    }),

  getEvents: () => request<{ events: EventItem[] }>('/api/events'),

  createEvent: (payload: {
    organizerId: string;
    eventName: string;
    basePrice: number;
    totalSupply: number;
  }) =>
    request<{ event: EventItem }>('/api/events', {
      method: 'POST',
      body: JSON.stringify({
        ...payload,
        eventName: payload.eventName.trim().replace(/\s+/g, '_'),
      }),
    }),

  getTickets: () => request<{ tickets: Ticket[] }>('/api/tickets'),

  mintTicket: (payload: {
    organizerId: string;
    buyerId: string;
    eventId: number;
    fee: number;
  }) =>
    request<{ transaction: Transaction }>('/api/tickets', {
      method: 'POST',
      body: JSON.stringify(payload),
    }),

  getMempool: () =>
    request<{ mempoolCount: number; transactions: Transaction[] }>(
      '/api/mempool'
    ),

  createTransaction: (payload: {
    type: 'MINT' | 'RESALE' | 'CHECKIN';
    sender: string;
    receiver?: string;
    eventId?: number;
    ticketId?: number;
    amount?: number;
    fee: number;
  }) =>
    request<{ transaction: Transaction }>('/api/transactions', {
      method: 'POST',
      body: JSON.stringify(payload),
    }),

  mineBlock: (minerId: string) =>
    request<MineResponse>('/api/mine', {
      method: 'POST',
      body: JSON.stringify({ minerId }),
    }),

  verifyChain: () => request<VerifyResponse>('/api/verify'),
};
