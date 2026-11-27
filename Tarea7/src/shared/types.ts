export type LoanStatus = "active" | "paid";

export interface Client {
  id: number;
  fullName: string;
  cedula: string;
  phone: string;
  address: string;
  createdAt: string;
}

export interface ClientInput {
  fullName: string;
  cedula: string;
  phone: string;
  address: string;
}

export interface Loan {
  id: number;
  clientId: number;
  clientName?: string;
  vehicleBrand: string;
  vehicleModel: string;
  vehicleYear: number;
  vehiclePrice: number;
  downPayment: number;
  financedAmount: number;
  months: number;
  annualInterestRate: number;
  monthlyInterestRate: number;
  monthlyPayment: number;
  totalInterest: number;
  totalToPay: number;
  startDate: string;
  endDate: string;
  status: LoanStatus;
  paidAmount: number;
  balance: number;
  createdAt: string;
}

export interface LoanInput {
  clientId: number;
  vehicleBrand: string;
  vehicleModel: string;
  vehicleYear: number;
  vehiclePrice: number;
  downPayment: number;
  months: number;
  annualInterestRate: number;
  startDate: string;
}

export interface AmortizationRow {
  id: number;
  loanId: number;
  installmentNumber: number;
  dueDate: string;
  paymentAmount: number;
  principalAmount: number;
  interestAmount: number;
  remainingBalance: number;
  paid: number; // 0/1 in DB, exposed as number
  paidDate: string | null;
}

export interface Payment {
  id: number;
  loanId: number;
  amount: number;
  paymentDate: string;
  note: string | null;
  createdAt: string;
}

export interface PaymentInput {
  loanId: number;
  amount: number;
  paymentDate: string;
  note?: string;
}

export interface DashboardStats {
  totalClients: number;
  activeLoans: number;
  totalFinanced: number;
  totalReceived: number;
  totalPending: number;
}

export interface LoanReportRow extends Loan {
  clientName: string;
  cedula: string;
}

export interface ApiResult<T = void> {
  ok: boolean;
  data?: T;
  error?: string;
}
