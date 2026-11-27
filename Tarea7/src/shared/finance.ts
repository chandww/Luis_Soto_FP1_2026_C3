import type { AmortizationRow } from "./types";

export interface AmortizationInput {
  principal: number;
  annualRate: number;
  months: number;
  startDate: string; // YYYY-MM-DD
}

export interface LoanCalculation {
  financedAmount: number;
  monthlyRate: number;
  monthlyPayment: number;
  totalInterest: number;
  totalToPay: number;
  endDate: string;
  schedule: Array<{
    installmentNumber: number;
    dueDate: string;
    paymentAmount: number;
    principalAmount: number;
    interestAmount: number;
    remainingBalance: number;
  }>;
}

export function round2(n: number): number {
  return Math.round((n + Number.EPSILON) * 100) / 100;
}

export function addMonths(dateStr: string, monthsToAdd: number): string {
  const [y, m, d] = dateStr.split("-").map(Number);
  const base = new Date(y, m - 1, d);
  const targetMonthIndex = base.getMonth() + monthsToAdd;
  const result = new Date(base.getFullYear(), targetMonthIndex, 1);
  const lastDay = new Date(result.getFullYear(), result.getMonth() + 1, 0).getDate();
  result.setDate(Math.min(d, lastDay));
  const yyyy = result.getFullYear();
  const mm = String(result.getMonth() + 1).padStart(2, "0");
  const dd = String(result.getDate()).padStart(2, "0");
  return `${yyyy}-${mm}-${dd}`;
}

export function calculateMonthlyPayment(principal: number, annualRate: number, months: number): number {
  if (months <= 0) return 0;
  if (annualRate === 0) return round2(principal / months);
  const i = annualRate / 100 / 12;
  const pow = Math.pow(1 + i, months);
  return round2((principal * (i * pow)) / (pow - 1));
}

export function calculateLoan(input: AmortizationInput): LoanCalculation {
  const principal = round2(input.principal);
  const monthlyRate = input.annualRate / 100 / 12;
  const monthlyPayment = calculateMonthlyPayment(principal, input.annualRate, input.months);

  let balance = principal;
  let totalInterest = 0;
  const schedule: LoanCalculation["schedule"] = [];

  for (let n = 1; n <= input.months; n++) {
    const interestAmount = input.annualRate === 0 ? 0 : round2(balance * monthlyRate);
    let principalAmount = round2(monthlyPayment - interestAmount);
    let paymentAmount = monthlyPayment;

    // Last installment adjustment to avoid penny drift
    if (n === input.months) {
      principalAmount = round2(balance);
      paymentAmount = round2(principalAmount + interestAmount);
      balance = 0;
    } else {
      balance = round2(balance - principalAmount);
      if (balance < 0) balance = 0;
    }

    totalInterest = round2(totalInterest + interestAmount);
    schedule.push({
      installmentNumber: n,
      dueDate: addMonths(input.startDate, n),
      paymentAmount,
      principalAmount,
      interestAmount,
      remainingBalance: balance,
    });
  }

  const totalToPay = round2(principal + totalInterest);
  const endDate = schedule.length ? schedule[schedule.length - 1].dueDate : input.startDate;

  return {
    financedAmount: principal,
    monthlyRate,
    monthlyPayment,
    totalInterest,
    totalToPay,
    endDate,
    schedule,
  };
}

export function formatRD(value: number): string {
  return new Intl.NumberFormat("es-DO", {
    style: "currency",
    currency: "DOP",
    minimumFractionDigits: 2,
    maximumFractionDigits: 2,
  }).format(value).replace("DOP", "RD$");
}

export function formatDate(dateStr: string): string {
  if (!dateStr) return "";
  const [y, m, d] = dateStr.split("-").map(Number);
  if (!y || !m || !d) return dateStr;
  return new Date(y, m - 1, d).toLocaleDateString("es-DO");
}
