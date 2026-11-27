import { useEffect, useState } from "react";
import { formatRD, formatDate } from "../lib/format";

type Loan = any;
type Amort = any;

export default function Reports() {
  const [loans, setLoans] = useState<Loan[]>([]);
  const [selectedLoan, setSelectedLoan] = useState<Loan | null>(null);
  const [amort, setAmort] = useState<Amort[]>([]);
  const [clientFilter, setClientFilter] = useState<string>("");
  const [error, setError] = useState("");
  const [msg, setMsg] = useState("");

  const load = async () => {
    const res = await window.api.reports.loans();
    if (res.ok) setLoans(res.data as any);
    else setError(res.error || "Error cargando reportes");
  };
  useEffect(() => { load(); }, []);

  const clients = Array.from(new Map(loans.map(l => [l.clientId, { id: l.clientId, name: l.clientName, cedula: l.cedula }])).values());
  const filtered = clientFilter ? loans.filter(l => String(l.clientId) === clientFilter) : loans;
  const totals = filtered.reduce((acc, l) => ({
    financed: acc.financed + Number(l.financedAmount),
    pending: acc.pending + Number(l.balance),
    monthly: acc.monthly + Number(l.monthlyPayment),
  }), { financed: 0, pending: 0, monthly: 0 });

  const openLoan = async (l: Loan) => {
    setSelectedLoan(l);
    const res = await window.api.loans.amortization(l.id);
    if (res.ok) setAmort(res.data as any);
    else setError(res.error || "Error cargando amortización");
  };

  const exportPdf = async (title: string, html: string, name: string) => {
    setMsg(""); setError("");
    const res = await window.api.reports.exportPdf({ title, html, suggestedName: name });
    if (res.ok && !(res.data as any)?.canceled) setMsg(`PDF exportado: ${(res.data as any).filePath}`);
    else if (!res.ok) setError(res.error || "Error exportando PDF");
  };

  const generalHtml = () => `
    <table><thead><tr>
      <th>Cliente</th><th>Vehículo</th><th>Precio</th><th>Inicial</th><th>Financiado</th><th>Interés</th><th>Meses</th><th>Cuota</th><th>Saldo</th><th>Estado</th>
    </tr></thead><tbody>
    ${filtered.map(l=>`<tr>
      <td>${l.clientName}</td><td>${l.vehicleBrand} ${l.vehicleModel} ${l.vehicleYear}</td>
      <td class="right">${formatRD(l.vehiclePrice)}</td><td class="right">${formatRD(l.downPayment)}</td>
      <td class="right">${formatRD(l.financedAmount)}</td><td class="right">${l.annualInterestRate}%</td>
      <td class="right">${l.months}</td><td class="right">${formatRD(l.monthlyPayment)}</td>
      <td class="right">${formatRD(l.balance)}</td><td>${l.status==='paid'?'Pagado':'Activo'}</td>
    </tr>`).join("")}
    </tbody></table>
    <p><b>Total financiado:</b> ${formatRD(totals.financed)} &nbsp; <b>Total pendiente:</b> ${formatRD(totals.pending)}</p>`;

  const amortHtml = (l: Loan, rows: Amort[]) => `
    <p><b>Cliente:</b> ${l.clientName} (${l.cedula || ""})<br/>
    <b>Vehículo:</b> ${l.vehicleBrand} ${l.vehicleModel} ${l.vehicleYear}<br/>
    <b>Financiado:</b> ${formatRD(l.financedAmount)} &nbsp; <b>Cuota:</b> ${formatRD(l.monthlyPayment)} &nbsp; <b>Interés anual:</b> ${l.annualInterestRate}% &nbsp; <b>Meses:</b> ${l.months}</p>
    <table><thead><tr><th>Cuota</th><th>Fecha</th><th>Pago</th><th>Capital</th><th>Interés</th><th>Saldo</th><th>Estado</th></tr></thead><tbody>
    ${rows.map(r=>`<tr><td>${r.installmentNumber}</td><td>${formatDate(r.dueDate)}</td><td class="right">${formatRD(r.paymentAmount)}</td><td class="right">${formatRD(r.principalAmount)}</td><td class="right">${formatRD(r.interestAmount)}</td><td class="right">${formatRD(r.remainingBalance)}</td><td>${r.paid?'Pagada':'Pendiente'}</td></tr>`).join("")}
    </tbody></table>`;

  return (
    <div>
      <div className="mb-6 no-print">
        <h2 className="text-2xl font-semibold text-slate-900">Reportes</h2>
        <p className="text-slate-500 mt-1">Consulte, imprima y exporte reportes financieros.</p>
      </div>
      {error && <div className="mb-4 p-3 rounded bg-red-50 text-red-700 border border-red-200 no-print">{error}</div>}
      {msg && <div className="mb-4 p-3 rounded bg-emerald-50 text-emerald-700 border border-emerald-200 no-print">{msg}</div>}

      <div className="bg-white rounded-xl shadow-card border border-slate-200 p-5 mb-6 print-area">
        <div className="flex flex-wrap gap-3 justify-between items-center mb-4 no-print">
          <div className="flex gap-2 items-center">
            <label className="text-sm text-slate-600">Cliente:</label>
            <select className="border rounded-lg px-3 py-2" value={clientFilter} onChange={e=>setClientFilter(e.target.value)}>
              <option value="">Todos</option>
              {clients.map(c => <option key={c.id} value={c.id}>{c.name} - {c.cedula}</option>)}
            </select>
          </div>
          <div className="flex gap-2">
            <button className="px-3 py-2 rounded border" onClick={()=>window.print()}>Imprimir</button>
            <button className="px-3 py-2 rounded bg-brand-600 text-white" onClick={()=>exportPdf("Reporte General de Préstamos", generalHtml(), "reporte-prestamos.pdf")}>Exportar PDF</button>
          </div>
        </div>
        <h3 className="font-semibold text-lg mb-3">Reporte general de préstamos</h3>
        <div className="overflow-auto">
          <table className="w-full text-sm">
            <thead className="bg-slate-50"><tr>
              <th className="p-2 text-left">Cliente</th><th className="p-2 text-left">Vehículo</th><th className="p-2 text-right">Precio</th><th className="p-2 text-right">Inicial</th><th className="p-2 text-right">Financiado</th><th className="p-2 text-right">Interés</th><th className="p-2 text-right">Meses</th><th className="p-2 text-right">Cuota</th><th className="p-2 text-right">Saldo</th><th className="p-2">Estado</th>
            </tr></thead>
            <tbody>
              {filtered.map(l => (
                <tr key={l.id} className="border-t hover:bg-slate-50 cursor-pointer" onClick={()=>openLoan(l)}>
                  <td className="p-2">{l.clientName}</td>
                  <td className="p-2">{l.vehicleBrand} {l.vehicleModel} {l.vehicleYear}</td>
                  <td className="p-2 text-right">{formatRD(l.vehiclePrice)}</td>
                  <td className="p-2 text-right">{formatRD(l.downPayment)}</td>
                  <td className="p-2 text-right">{formatRD(l.financedAmount)}</td>
                  <td className="p-2 text-right">{l.annualInterestRate}%</td>
                  <td className="p-2 text-right">{l.months}</td>
                  <td className="p-2 text-right">{formatRD(l.monthlyPayment)}</td>
                  <td className="p-2 text-right">{formatRD(l.balance)}</td>
                  <td className="p-2 text-center">{l.status==='paid'?'Pagado':'Activo'}</td>
                </tr>
              ))}
              {filtered.length===0 && <tr><td className="p-4 text-slate-500" colSpan={10}>No hay préstamos para mostrar.</td></tr>}
            </tbody>
          </table>
        </div>
        <div className="mt-4 flex gap-6 text-sm text-slate-700">
          <div><span className="text-slate-500">Total financiado:</span> <b>{formatRD(totals.financed)}</b></div>
          <div><span className="text-slate-500">Saldo pendiente:</span> <b>{formatRD(totals.pending)}</b></div>
        </div>
      </div>

      {selectedLoan && (
        <div className="bg-white rounded-xl shadow-card border border-slate-200 p-5 print-area">
          <div className="flex flex-wrap justify-between gap-3 mb-4">
            <div>
              <h3 className="font-semibold text-lg">Reporte de amortización</h3>
              <div className="text-sm text-slate-600">{selectedLoan.clientName} — {selectedLoan.vehicleBrand} {selectedLoan.vehicleModel} {selectedLoan.vehicleYear}</div>
            </div>
            <div className="flex gap-2 no-print">
              <button className="px-3 py-2 rounded border" onClick={()=>window.print()}>Imprimir</button>
              <button className="px-3 py-2 rounded bg-brand-600 text-white" onClick={()=>exportPdf(`Amortización - ${selectedLoan.clientName} - Préstamo #${selectedLoan.id}`, amortHtml(selectedLoan, amort), `amortizacion-prestamo-${selectedLoan.id}.pdf`)}>Exportar PDF</button>
            </div>
          </div>
          <div className="overflow-auto">
            <table className="w-full text-sm">
              <thead className="bg-slate-50"><tr>
                <th className="p-2">Cuota</th><th className="p-2">Fecha</th><th className="p-2 text-right">Pago</th><th className="p-2 text-right">Capital</th><th className="p-2 text-right">Interés</th><th className="p-2 text-right">Saldo</th><th className="p-2">Estado</th>
              </tr></thead>
              <tbody>
                {amort.map(r => (
                  <tr key={r.id} className="border-t">
                    <td className="p-2 text-center">{r.installmentNumber}</td>
                    <td className="p-2">{formatDate(r.dueDate)}</td>
                    <td className="p-2 text-right">{formatRD(r.paymentAmount)}</td>
                    <td className="p-2 text-right">{formatRD(r.principalAmount)}</td>
                    <td className="p-2 text-right">{formatRD(r.interestAmount)}</td>
                    <td className="p-2 text-right">{formatRD(r.remainingBalance)}</td>
                    <td className="p-2 text-center">{r.paid ? 'Pagada' : 'Pendiente'}</td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        </div>
      )}
    </div>
  );
}
