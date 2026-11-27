import { ipcMain, dialog, BrowserWindow } from "electron";
import fs from "fs";
import { all, get, run, transaction, lastInsertRowId } from "./db";
import { calculateLoan, round2 } from "../shared/finance";
import type { ClientInput, LoanInput, PaymentInput, ApiResult } from "../shared/types";

function ok<T>(data: T): ApiResult<T> { return { ok: true, data }; }
function err(error: unknown): ApiResult<never> {
  const message = error instanceof Error ? error.message : String(error);
  return { ok: false, error: message };
}

function mapClient(r: any) {
  return { id: r.id, fullName: r.full_name, cedula: r.cedula, phone: r.phone, address: r.address, createdAt: r.created_at };
}
function mapLoan(r: any) {
  return {
    id: r.id, clientId: r.client_id, clientName: r.client_name, cedula: r.cedula,
    vehicleBrand: r.vehicle_brand, vehicleModel: r.vehicle_model, vehicleYear: r.vehicle_year,
    vehiclePrice: r.vehicle_price, downPayment: r.down_payment, financedAmount: r.financed_amount,
    months: r.months, annualInterestRate: r.annual_interest_rate, monthlyInterestRate: r.monthly_interest_rate,
    monthlyPayment: r.monthly_payment, totalInterest: r.total_interest, totalToPay: r.total_to_pay,
    startDate: r.start_date, endDate: r.end_date, status: r.status, paidAmount: r.paid_amount ?? 0,
    balance: r.balance ?? r.total_to_pay, createdAt: r.created_at,
  };
}
function mapAmort(r: any) {
  return {
    id: r.id, loanId: r.loan_id, installmentNumber: r.installment_number, dueDate: r.due_date,
    paymentAmount: r.payment_amount, principalAmount: r.principal_amount, interestAmount: r.interest_amount,
    remainingBalance: r.remaining_balance, paid: r.paid, paidDate: r.paid_date,
  };
}
function mapPayment(r: any) {
  return { id: r.id, loanId: r.loan_id, amount: r.amount, paymentDate: r.payment_date, note: r.note, createdAt: r.created_at };
}

function recalcLoanStatus(loanId: number) {
  const row = get<any>(`SELECT COUNT(*) as total, SUM(CASE WHEN paid=1 THEN 1 ELSE 0 END) as paidCount FROM amortization WHERE loan_id=?`, [loanId]);
  const status = row && row.total > 0 && row.paidCount === row.total ? "paid" : "active";
  run(`UPDATE loans SET status=? WHERE id=?`, [status, loanId]);
}

function loanSelectBase() {
  return `
    SELECT l.*, c.full_name as client_name, c.cedula as cedula,
      COALESCE((SELECT SUM(amount) FROM payments p WHERE p.loan_id=l.id),0) as paid_amount,
      CASE
        WHEN l.status='paid' THEN 0
        ELSE COALESCE((SELECT a.remaining_balance FROM amortization a WHERE a.loan_id=l.id AND a.paid=0 ORDER BY a.installment_number ASC LIMIT 1), l.total_to_pay)
      END as balance
    FROM loans l JOIN clients c ON c.id=l.client_id
  `;
}

export function registerIpc() {
  ipcMain.handle("clients:list", (_e, search?: string) => {
    try {
      const q = (search ?? "").trim();
      const rows = q
        ? all(`SELECT * FROM clients WHERE full_name LIKE ? OR cedula LIKE ? ORDER BY created_at DESC`, [`%${q}%`, `%${q}%`])
        : all(`SELECT * FROM clients ORDER BY created_at DESC`);
      return ok(rows.map(mapClient));
    } catch (e) { return err(e); }
  });

  ipcMain.handle("clients:get", (_e, id: number) => {
    try { const r = get(`SELECT * FROM clients WHERE id=?`, [id]); return ok(r ? mapClient(r) : null); }
    catch (e) { return err(e); }
  });

  ipcMain.handle("clients:create", (_e, input: ClientInput) => {
    try {
      if (!input.fullName?.trim() || !input.cedula?.trim()) return err("Nombre y cédula son obligatorios.");
      run(`INSERT INTO clients(full_name,cedula,phone,address) VALUES (?,?,?,?)`,
        [input.fullName.trim(), input.cedula.trim(), input.phone?.trim() || "", input.address?.trim() || ""]);
      return ok(mapClient(get(`SELECT * FROM clients WHERE id=?`, [lastInsertRowId()])));
    } catch (e: any) {
      if (String(e?.message).includes("UNIQUE")) return err("Ya existe un cliente con esa cédula.");
      return err(e);
    }
  });

  ipcMain.handle("clients:update", (_e, id: number, input: ClientInput) => {
    try {
      if (!input.fullName?.trim() || !input.cedula?.trim()) return err("Nombre y cédula son obligatorios.");
      run(`UPDATE clients SET full_name=?, cedula=?, phone=?, address=? WHERE id=?`,
        [input.fullName.trim(), input.cedula.trim(), input.phone?.trim() || "", input.address?.trim() || "", id]);
      return ok(mapClient(get(`SELECT * FROM clients WHERE id=?`, [id])));
    } catch (e: any) {
      if (String(e?.message).includes("UNIQUE")) return err("Ya existe un cliente con esa cédula.");
      return err(e);
    }
  });

  ipcMain.handle("clients:delete", (_e, id: number) => {
    try {
      const count = get<any>(`SELECT COUNT(*) as c FROM loans WHERE client_id=?`, [id]);
      if ((count?.c ?? 0) > 0) return err("No se puede eliminar el cliente porque tiene préstamos registrados. El historial financiero debe conservarse.");
      run(`DELETE FROM clients WHERE id=?`, [id]);
      return ok(true);
    } catch (e) { return err(e); }
  });

  ipcMain.handle("loans:list", (_e, filter?: { clientId?: number; status?: string; search?: string }) => {
    try {
      const where: string[] = [];
      const params: any[] = [];
      if (filter?.clientId) { where.push("l.client_id=?"); params.push(filter.clientId); }
      if (filter?.status) { where.push("l.status=?"); params.push(filter.status); }
      if (filter?.search?.trim()) {
        where.push("(c.full_name LIKE ? OR c.cedula LIKE ? OR l.vehicle_brand LIKE ? OR l.vehicle_model LIKE ?)");
        const s = `%${filter.search.trim()}%`; params.push(s, s, s, s);
      }
      const sql = loanSelectBase() + (where.length ? ` WHERE ${where.join(" AND ")}` : "") + " ORDER BY l.created_at DESC";
      return ok(all(sql, params).map(mapLoan));
    } catch (e) { return err(e); }
  });

  ipcMain.handle("loans:get", (_e, id: number) => {
    try { const r = get(loanSelectBase() + " WHERE l.id=?", [id]); return ok(r ? mapLoan(r) : null); }
    catch (e) { return err(e); }
  });

  ipcMain.handle("loans:create", (_e, input: LoanInput) => {
    try {
      const client = get(`SELECT id FROM clients WHERE id=?`, [input.clientId]);
      if (!client) return err("Cliente no encontrado.");
      if (input.vehiclePrice <= 0) return err("El precio del vehículo debe ser mayor que cero.");
      if (input.downPayment < 0) return err("La inicial no puede ser negativa.");
      if (input.downPayment > input.vehiclePrice) return err("La inicial no puede ser mayor que el precio del vehículo.");
      if (input.months <= 0) return err("La cantidad de meses debe ser mayor que cero.");
      if (input.annualInterestRate < 0) return err("El interés no puede ser negativo.");
      const financed = round2(input.vehiclePrice - input.downPayment);
      if (financed <= 0) return err("El capital financiado debe ser mayor que cero.");
      const calc = calculateLoan({ principal: financed, annualRate: input.annualInterestRate, months: input.months, startDate: input.startDate });

      const loanId = transaction(() => {
        run(`
          INSERT INTO loans(client_id,vehicle_brand,vehicle_model,vehicle_year,vehicle_price,down_payment,financed_amount,months,annual_interest_rate,monthly_interest_rate,monthly_payment,total_interest,total_to_pay,start_date,end_date,status)
          VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)
        `, [
          input.clientId, input.vehicleBrand.trim(), input.vehicleModel.trim(), input.vehicleYear,
          round2(input.vehiclePrice), round2(input.downPayment), calc.financedAmount, input.months,
          input.annualInterestRate, calc.monthlyRate, calc.monthlyPayment, calc.totalInterest, calc.totalToPay,
          input.startDate, calc.endDate, "active"
        ]);
        const id = lastInsertRowId();
        for (const row of calc.schedule) {
          run(`INSERT INTO amortization(loan_id,installment_number,due_date,payment_amount,principal_amount,interest_amount,remaining_balance,paid,paid_date)
               VALUES (?,?,?,?,?,?,?,?,NULL)`,
            [id, row.installmentNumber, row.dueDate, row.paymentAmount, row.principalAmount, row.interestAmount, row.remainingBalance, 0]);
        }
        return id;
      });

      return ok(mapLoan(get(loanSelectBase() + " WHERE l.id=?", [loanId])));
    } catch (e) { return err(e); }
  });

  ipcMain.handle("loans:delete", (_e, id: number) => {
    try {
      const payments = get<any>(`SELECT COUNT(*) as c FROM payments WHERE loan_id=?`, [id]);
      if ((payments?.c ?? 0) > 0) return err("No se puede eliminar un préstamo con pagos registrados. El historial financiero debe conservarse.");
      transaction(() => {
        run(`DELETE FROM amortization WHERE loan_id=?`, [id]);
        run(`DELETE FROM loans WHERE id=?`, [id]);
      });
      return ok(true);
    } catch (e) { return err(e); }
  });

  ipcMain.handle("loans:amortization", (_e, loanId: number) => {
    try { return ok(all(`SELECT * FROM amortization WHERE loan_id=? ORDER BY installment_number ASC`, [loanId]).map(mapAmort)); }
    catch (e) { return err(e); }
  });

  ipcMain.handle("payments:list", (_e, loanId: number) => {
    try { return ok(all(`SELECT * FROM payments WHERE loan_id=? ORDER BY payment_date DESC, id DESC`, [loanId]).map(mapPayment)); }
    catch (e) { return err(e); }
  });

  ipcMain.handle("payments:create", (_e, input: PaymentInput) => {
    try {
      const loan = get<any>(`SELECT * FROM loans WHERE id=?`, [input.loanId]);
      if (!loan) return err("Préstamo no encontrado.");
      const amount = round2(input.amount);
      if (amount <= 0) return err("El monto del pago debe ser mayor que cero.");

      transaction(() => {
        const unpaid = all<any>(`SELECT * FROM amortization WHERE loan_id=? AND paid=0 ORDER BY installment_number ASC`, [input.loanId]);
        const remaining = round2(unpaid.reduce((s, r) => s + Number(r.payment_amount), 0));
        if (remaining <= 0) throw new Error("El préstamo ya está completamente pagado.");
        if (amount - remaining > 0.01) throw new Error(`El pago excede el saldo pendiente (RD$ ${remaining.toFixed(2)}).`);

        run(`INSERT INTO payments(loan_id,amount,payment_date,note) VALUES (?,?,?,?)`,
          [input.loanId, amount, input.paymentDate, input.note?.trim() || null]);

        let left = amount;
        for (const inst of unpaid) {
          if (left <= 0.009) break;
          const due = round2(Number(inst.payment_amount));
          if (left + 0.009 >= due) {
            run(`UPDATE amortization SET paid=1, paid_date=? WHERE id=?`, [input.paymentDate, inst.id]);
            left = round2(left - due);
          } else {
            // Partial: reduce current installment, rebuild following from new balance.
            const prevRow = get<any>(`SELECT remaining_balance FROM amortization WHERE loan_id=? AND installment_number=?`, [input.loanId, Number(inst.installment_number) - 1]);
            const prevBalance = Number(inst.installment_number) === 1 ? Number(loan.financed_amount) : Number(prevRow?.remaining_balance ?? loan.financed_amount);
            const principalPaidNow = round2(Math.min(prevBalance, left)); // approximate as principal reduction
            // Better: apply to installment amount directly
            const newPayment = round2(due - left);
            const monthlyRate = Number(loan.monthly_interest_rate);
            let curInterest = loan.annual_interest_rate === 0 ? 0 : round2(prevBalance * monthlyRate);
            curInterest = Math.min(curInterest, newPayment);
            const curPrincipal = round2(newPayment - curInterest);
            let balance = round2(Math.max(0, prevBalance - curPrincipal));
            run(`UPDATE amortization SET payment_amount=?, principal_amount=?, interest_amount=?, remaining_balance=?, paid=0, paid_date=NULL WHERE id=?`,
              [newPayment, curPrincipal, curInterest, balance, inst.id]);
            const following = all<any>(`SELECT * FROM amortization WHERE loan_id=? AND installment_number>? ORDER BY installment_number ASC`, [input.loanId, inst.installment_number]);
            for (let i = 0; i < following.length; i++) {
              const f = following[i];
              const isLast = i === following.length - 1;
              const interestF = loan.annual_interest_rate === 0 ? 0 : round2(balance * monthlyRate);
              let payF = round2(Number(loan.monthly_payment));
              let prinF = round2(payF - interestF);
              if (isLast) { prinF = round2(balance); payF = round2(prinF + interestF); balance = 0; }
              else { balance = round2(Math.max(0, balance - prinF)); }
              run(`UPDATE amortization SET payment_amount=?, principal_amount=?, interest_amount=?, remaining_balance=?, paid=0, paid_date=NULL WHERE id=?`,
                [payF, prinF, interestF, balance, f.id]);
            }
            left = 0;
          }
        }
        recalcLoanStatus(input.loanId);
      });
      return ok(true);
    } catch (e) { return err(e); }
  });

  ipcMain.handle("dashboard:stats", () => {
    try {
      const totalClients = Number(get<any>(`SELECT COUNT(*) as c FROM clients`)?.c ?? 0);
      const activeLoans = Number(get<any>(`SELECT COUNT(*) as c FROM loans WHERE status='active'`)?.c ?? 0);
      const totalFinanced = Number(get<any>(`SELECT COALESCE(SUM(financed_amount),0) as s FROM loans`)?.s ?? 0);
      const totalReceived = Number(get<any>(`SELECT COALESCE(SUM(amount),0) as s FROM payments`)?.s ?? 0);
      const totalToPay = Number(get<any>(`SELECT COALESCE(SUM(total_to_pay),0) as s FROM loans`)?.s ?? 0);
      const totalPending = round2(Math.max(0, totalToPay - totalReceived));
      return ok({ totalClients, activeLoans, totalFinanced, totalReceived, totalPending });
    } catch (e) { return err(e); }
  });

  ipcMain.handle("reports:loans", () => {
    try { return ok(all(loanSelectBase() + " ORDER BY l.created_at DESC").map(mapLoan)); }
    catch (e) { return err(e); }
  });

  ipcMain.handle("reports:export-pdf", async (e, payload: { title: string; html: string; suggestedName: string }) => {
    try {
      const win = BrowserWindow.fromWebContents(e.sender);
      if (!win) return err("Ventana no disponible.");
      const { canceled, filePath } = await dialog.showSaveDialog(win, {
        title: "Exportar PDF",
        defaultPath: payload.suggestedName || "reporte.pdf",
        filters: [{ name: "PDF", extensions: ["pdf"] }],
      });
      if (canceled || !filePath) return ok({ canceled: true });

      const pdfWin = new BrowserWindow({ show: false, webPreferences: { sandbox: true } });
      const fullHtml = `<!doctype html><html><head><meta charset="UTF-8"><style>
        body{font-family:Arial,sans-serif;padding:24px;color:#0f172a}
        h1{font-size:20px;margin:0 0 4px} .sub{color:#475569;font-size:12px;margin-bottom:16px}
        table{width:100%;border-collapse:collapse;font-size:11px}
        th,td{border:1px solid #cbd5e1;padding:6px;text-align:left;vertical-align:top}
        th{background:#e2e8f0} .right{text-align:right}
      </style></head><body><h1>${payload.title}</h1><div class="sub">Generado: ${new Date().toLocaleString("es-DO")}</div>${payload.html}</body></html>`;
      await pdfWin.loadURL("data:text/html;charset=utf-8," + encodeURIComponent(fullHtml));
      const data = await pdfWin.webContents.printToPDF({ printBackground: true, pageSize: "A4", landscape: true, margins: { top: 0.4, bottom: 0.4, left: 0.4, right: 0.4 } as any });
      fs.writeFileSync(filePath, data);
      pdfWin.close();
      return ok({ canceled: false, filePath });
    } catch (e2) { return err(e2); }
  });
}
