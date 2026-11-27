import { useEffect, useMemo, useState } from "react";
import { formatRD, formatDate, todayISO } from "../lib/format";

type Client = { id: number; fullName: string; cedula: string };
type Loan = any;
type Amort = any;
type Payment = any;

function calcPreview(price: number, down: number, months: number, rate: number) {
  const P = Math.max(0, price - down);
  const i = rate / 100 / 12;
  let payment = 0;
  if (months > 0) payment = rate === 0 ? P / months : P * (i * Math.pow(1 + i, months)) / (Math.pow(1 + i, months) - 1);
  const total = payment * months;
  return { financed: P, payment, totalInterest: Math.max(0, total - P), total };
}

export default function Loans() {
  const [clients, setClients] = useState<Client[]>([]);
  const [loans, setLoans] = useState<Loan[]>([]);
  const [selected, setSelected] = useState<Loan | null>(null);
  const [amort, setAmort] = useState<Amort[]>([]);
  const [payments, setPayments] = useState<Payment[]>([]);
  const [search, setSearch] = useState("");
  const [error, setError] = useState("");
  const [okMsg, setOkMsg] = useState("");
  const [payAmount, setPayAmount] = useState("");
  const [payDate, setPayDate] = useState(todayISO());
  const [payNote, setPayNote] = useState("");

  const [form, setForm] = useState({
    clientId: "", vehicleBrand: "", vehicleModel: "", vehicleYear: String(new Date().getFullYear()),
    vehiclePrice: "", downPayment: "", months: "12", annualInterestRate: "12", startDate: todayISO(),
  });

  const preview = useMemo(() => calcPreview(Number(form.vehiclePrice||0), Number(form.downPayment||0), Number(form.months||0), Number(form.annualInterestRate||0)), [form]);

  const loadClients = async () => { const r = await window.api.clients.list(); if (r.ok) setClients(r.data as any); };
  const loadLoans = async (q = search) => { const r = await window.api.loans.list({ search: q }); if (r.ok) setLoans(r.data as any); };
  const loadDetail = async (loan: Loan) => {
    setSelected(loan);
    const [a, p] = await Promise.all([window.api.loans.amortization(loan.id), window.api.payments.list(loan.id)]);
    if (a.ok) setAmort(a.data as any); else setError(a.error || "Error amortización");
    if (p.ok) setPayments(p.data as any); else setError(p.error || "Error pagos");
  };

  useEffect(() => { loadClients(); loadLoans(""); }, []);

  const submit = async (e: React.FormEvent) => {
    e.preventDefault(); setError(""); setOkMsg("");
    if (!form.clientId) { setError("Seleccione un cliente."); return; }
    const payload = {
      clientId: Number(form.clientId),
      vehicleBrand: form.vehicleBrand, vehicleModel: form.vehicleModel, vehicleYear: Number(form.vehicleYear),
      vehiclePrice: Number(form.vehiclePrice), downPayment: Number(form.downPayment || 0),
      months: Number(form.months), annualInterestRate: Number(form.annualInterestRate || 0), startDate: form.startDate,
    };
    const res = await window.api.loans.create(payload);
    if (res.ok) {
      setOkMsg("Préstamo registrado y tabla de amortización generada.");
      setForm({ ...form, vehicleBrand: "", vehicleModel: "", vehiclePrice: "", downPayment: "" });
      await loadLoans();
      await loadDetail(res.data as any);
    } else setError(res.error || "Error creando préstamo");
  };

  const deleteLoan = async (id: number) => {
    if (!confirm("¿Eliminar este préstamo? Solo se permite si no tiene pagos registrados.")) return;
    const res = await window.api.loans.delete(id);
    if (res.ok) { setOkMsg("Préstamo eliminado."); setSelected(null); setAmort([]); setPayments([]); loadLoans(); }
    else setError(res.error || "No se pudo eliminar");
  };

  const addPayment = async (e: React.FormEvent) => {
    e.preventDefault(); if (!selected) return;
    setError(""); setOkMsg("");
    const res = await window.api.payments.create({ loanId: selected.id, amount: Number(payAmount), paymentDate: payDate, note: payNote });
    if (res.ok) {
      setOkMsg("Pago registrado.");
      setPayAmount(""); setPayNote("");
      await loadLoans();
      const refreshed = (await window.api.loans.get(selected.id));
      if (refreshed.ok && refreshed.data) await loadDetail(refreshed.data as any);
    } else setError(res.error || "Error registrando pago");
  };

  return (
    <div>
      <div className="mb-6">
        <h2 className="text-2xl font-semibold text-slate-900">Préstamos</h2>
        <p className="text-slate-500 mt-1">Registre préstamos, genere amortización y registre pagos.</p>
      </div>
      {error && <div className="mb-4 p-3 rounded bg-red-50 text-red-700 border border-red-200">{error}</div>}
      {okMsg && <div className="mb-4 p-3 rounded bg-emerald-50 text-emerald-700 border border-emerald-200">{okMsg}</div>}

      <div className="grid grid-cols-1 xl:grid-cols-3 gap-6">
        <form onSubmit={submit} className="bg-white rounded-xl shadow-card border border-slate-200 p-5 space-y-3">
          <h3 className="font-semibold">Nuevo préstamo</h3>
          <div>
            <label className="block text-sm text-slate-600 mb-1">Cliente *</label>
            <select className="w-full border rounded-lg px-3 py-2" value={form.clientId} onChange={e=>setForm({...form, clientId:e.target.value})} required>
              <option value="">Seleccione...</option>
              {clients.map(c => <option key={c.id} value={c.id}>{c.fullName} - {c.cedula}</option>)}
            </select>
          </div>
          <div className="grid grid-cols-2 gap-3">
            <div><label className="block text-sm text-slate-600 mb-1">Marca *</label><input className="w-full border rounded-lg px-3 py-2" value={form.vehicleBrand} onChange={e=>setForm({...form,vehicleBrand:e.target.value})} required /></div>
            <div><label className="block text-sm text-slate-600 mb-1">Modelo *</label><input className="w-full border rounded-lg px-3 py-2" value={form.vehicleModel} onChange={e=>setForm({...form,vehicleModel:e.target.value})} required /></div>
          </div>
          <div className="grid grid-cols-2 gap-3">
            <div><label className="block text-sm text-slate-600 mb-1">Año *</label><input type="number" className="w-full border rounded-lg px-3 py-2" value={form.vehicleYear} onChange={e=>setForm({...form,vehicleYear:e.target.value})} required /></div>
            <div><label className="block text-sm text-slate-600 mb-1">Fecha inicio *</label><input type="date" className="w-full border rounded-lg px-3 py-2" value={form.startDate} onChange={e=>setForm({...form,startDate:e.target.value})} required /></div>
          </div>
          <div className="grid grid-cols-2 gap-3">
            <div><label className="block text-sm text-slate-600 mb-1">Precio vehículo (RD$) *</label><input type="number" min="0" step="0.01" className="w-full border rounded-lg px-3 py-2" value={form.vehiclePrice} onChange={e=>setForm({...form,vehiclePrice:e.target.value})} required /></div>
            <div><label className="block text-sm text-slate-600 mb-1">Inicial (RD$)</label><input type="number" min="0" step="0.01" className="w-full border rounded-lg px-3 py-2" value={form.downPayment} onChange={e=>setForm({...form,downPayment:e.target.value})} /></div>
          </div>
          <div className="grid grid-cols-2 gap-3">
            <div><label className="block text-sm text-slate-600 mb-1">Meses *</label><input type="number" min="1" className="w-full border rounded-lg px-3 py-2" value={form.months} onChange={e=>setForm({...form,months:e.target.value})} required /></div>
            <div><label className="block text-sm text-slate-600 mb-1">Interés anual (%)</label><input type="number" min="0" step="0.01" className="w-full border rounded-lg px-3 py-2" value={form.annualInterestRate} onChange={e=>setForm({...form,annualInterestRate:e.target.value})} /></div>
          </div>
          <div className="bg-slate-50 border rounded-lg p-3 text-sm space-y-1">
            <div className="flex justify-between"><span>Capital financiado</span><b>{formatRD(preview.financed)}</b></div>
            <div className="flex justify-between"><span>Cuota mensual</span><b>{formatRD(preview.payment)}</b></div>
            <div className="flex justify-between"><span>Total intereses</span><b>{formatRD(preview.totalInterest)}</b></div>
            <div className="flex justify-between"><span>Total a pagar</span><b>{formatRD(preview.total)}</b></div>
          </div>
          <button type="submit" className="w-full px-4 py-2 rounded-lg bg-brand-600 text-white hover:bg-brand-700">Registrar préstamo</button>
        </form>

        <div className="xl:col-span-2 space-y-6">
          <div className="bg-white rounded-xl shadow-card border border-slate-200 p-5">
            <div className="flex gap-2 mb-4">
              <input className="flex-1 border rounded-lg px-3 py-2" placeholder="Buscar por cliente, cédula o vehículo..." value={search} onChange={e=>setSearch(e.target.value)} onKeyDown={e=>e.key==='Enter'&&loadLoans()} />
              <button className="px-4 py-2 rounded-lg bg-slate-800 text-white" onClick={()=>loadLoans()}>Buscar</button>
            </div>
            <div className="overflow-auto max-h-72">
              <table className="w-full text-sm">
                <thead className="bg-slate-50 text-slate-600 sticky top-0"><tr>
                  <th className="p-2 text-left">Cliente</th><th className="p-2 text-left">Vehículo</th><th className="p-2 text-right">Cuota</th><th className="p-2 text-right">Saldo</th><th className="p-2">Estado</th><th className="p-2"></th>
                </tr></thead>
                <tbody>
                  {loans.map(l => (
                    <tr key={l.id} className={`border-t cursor-pointer ${selected?.id===l.id?'bg-blue-50':''}`} onClick={()=>loadDetail(l)}>
                      <td className="p-2">{l.clientName}</td>
                      <td className="p-2">{l.vehicleBrand} {l.vehicleModel} {l.vehicleYear}</td>
                      <td className="p-2 text-right">{formatRD(l.monthlyPayment)}</td>
                      <td className="p-2 text-right">{formatRD(l.balance)}</td>
                      <td className="p-2 text-center"><span className={`px-2 py-0.5 rounded text-xs ${l.status==='paid'?'bg-emerald-100 text-emerald-700':'bg-amber-100 text-amber-700'}`}>{l.status==='paid'?'Pagado':'Activo'}</span></td>
                      <td className="p-2 text-center"><button className="text-red-600" onClick={(ev)=>{ev.stopPropagation(); deleteLoan(l.id);}}>Eliminar</button></td>
                    </tr>
                  ))}
                  {loans.length===0 && <tr><td className="p-4 text-slate-500" colSpan={6}>No hay préstamos.</td></tr>}
                </tbody>
              </table>
            </div>
          </div>

          {selected && (
            <div className="bg-white rounded-xl shadow-card border border-slate-200 p-5 space-y-5">
              <div className="flex flex-wrap gap-4 justify-between items-start">
                <div>
                  <h3 className="font-semibold text-lg">Detalle del préstamo #{selected.id}</h3>
                  <div className="text-sm text-slate-600">{selected.clientName} — {selected.vehicleBrand} {selected.vehicleModel} {selected.vehicleYear}</div>
                </div>
                <div className={`px-3 py-1 rounded-full text-sm font-medium ${selected.status==='paid'?'bg-emerald-100 text-emerald-700':'bg-amber-100 text-amber-700'}`}>{selected.status==='paid'?'Completamente pagado':'Activo'}</div>
              </div>
              <div className="grid grid-cols-2 md:grid-cols-4 gap-3 text-sm">
                <div className="bg-slate-50 p-3 rounded"><div className="text-slate-500">Capital financiado</div><div className="font-semibold">{formatRD(selected.financedAmount)}</div></div>
                <div className="bg-slate-50 p-3 rounded"><div className="text-slate-500">Cuota mensual</div><div className="font-semibold">{formatRD(selected.monthlyPayment)}</div></div>
                <div className="bg-slate-50 p-3 rounded"><div className="text-slate-500">Total pagado</div><div className="font-semibold text-emerald-600">{formatRD(selected.paidAmount)}</div></div>
                <div className="bg-slate-50 p-3 rounded"><div className="text-slate-500">Saldo pendiente</div><div className="font-semibold text-amber-600">{formatRD(selected.balance)}</div></div>
              </div>

              <div className="grid grid-cols-1 lg:grid-cols-2 gap-5">
                <form onSubmit={addPayment} className="border rounded-lg p-4 space-y-3">
                  <h4 className="font-medium">Registrar pago</h4>
                  <div className="grid grid-cols-2 gap-3">
                    <div><label className="block text-sm text-slate-600 mb-1">Monto (RD$)</label><input type="number" min="0.01" step="0.01" className="w-full border rounded px-3 py-2" value={payAmount} onChange={e=>setPayAmount(e.target.value)} required disabled={selected.status==='paid'} /></div>
                    <div><label className="block text-sm text-slate-600 mb-1">Fecha</label><input type="date" className="w-full border rounded px-3 py-2" value={payDate} onChange={e=>setPayDate(e.target.value)} required disabled={selected.status==='paid'} /></div>
                  </div>
                  <div><label className="block text-sm text-slate-600 mb-1">Nota</label><input className="w-full border rounded px-3 py-2" value={payNote} onChange={e=>setPayNote(e.target.value)} disabled={selected.status==='paid'} /></div>
                  <button className="px-4 py-2 rounded bg-emerald-600 text-white disabled:opacity-50" disabled={selected.status==='paid'}>Registrar pago</button>
                </form>
                <div className="border rounded-lg p-4">
                  <h4 className="font-medium mb-2">Historial de pagos</h4>
                  <div className="overflow-auto max-h-48">
                    <table className="w-full text-sm"><thead className="bg-slate-50"><tr><th className="p-2 text-left">Fecha</th><th className="p-2 text-right">Monto</th><th className="p-2 text-left">Nota</th></tr></thead>
                      <tbody>
                        {payments.map(p => <tr key={p.id} className="border-t"><td className="p-2">{formatDate(p.paymentDate)}</td><td className="p-2 text-right">{formatRD(p.amount)}</td><td className="p-2">{p.note||'-'}</td></tr>)}
                        {payments.length===0 && <tr><td className="p-2 text-slate-500" colSpan={3}>Sin pagos registrados.</td></tr>}
                      </tbody>
                    </table>
                  </div>
                </div>
              </div>

              <div>
                <h4 className="font-medium mb-2">Tabla de amortización</h4>
                <div className="overflow-auto max-h-[28rem] border rounded-lg">
                  <table className="w-full text-sm">
                    <thead className="bg-slate-50 sticky top-0"><tr>
                      <th className="p-2">Cuota</th><th className="p-2">Vencimiento</th><th className="p-2 text-right">Pago</th><th className="p-2 text-right">Capital</th><th className="p-2 text-right">Interés</th><th className="p-2 text-right">Saldo</th><th className="p-2">Estado</th>
                    </tr></thead>
                    <tbody>
                      {amort.map(a => (
                        <tr key={a.id} className={`border-t ${a.paid ? 'bg-emerald-50/50' : ''}`}>
                          <td className="p-2 text-center">{a.installmentNumber}</td>
                          <td className="p-2">{formatDate(a.dueDate)}</td>
                          <td className="p-2 text-right">{formatRD(a.paymentAmount)}</td>
                          <td className="p-2 text-right">{formatRD(a.principalAmount)}</td>
                          <td className="p-2 text-right">{formatRD(a.interestAmount)}</td>
                          <td className="p-2 text-right">{formatRD(a.remainingBalance)}</td>
                          <td className="p-2 text-center">{a.paid ? <span className="text-emerald-700 text-xs">Pagada</span> : <span className="text-slate-500 text-xs">Pendiente</span>}</td>
                        </tr>
                      ))}
                    </tbody>
                  </table>
                </div>
              </div>
            </div>
          )}
        </div>
      </div>
    </div>
  );
}
