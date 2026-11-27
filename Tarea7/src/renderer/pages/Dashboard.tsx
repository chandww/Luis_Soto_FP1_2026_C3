import { useEffect, useState } from "react";
import { formatRD } from "../lib/format";

type Stats = { totalClients: number; activeLoans: number; totalFinanced: number; totalReceived: number; totalPending: number };

function Card({ title, value, tone }: { title: string; value: string; tone: string }) {
  return (
    <div className="bg-white rounded-xl shadow-card p-5 border border-slate-200">
      <div className="text-sm text-slate-500">{title}</div>
      <div className={`mt-2 text-2xl font-semibold ${tone}`}>{value}</div>
    </div>
  );
}

export default function Dashboard() {
  const [stats, setStats] = useState<Stats | null>(null);
  const [error, setError] = useState("");

  const load = async () => {
    const res = await window.api.dashboard.stats();
    if (res.ok) setStats(res.data as Stats);
    else setError(res.error || "Error cargando dashboard");
  };

  useEffect(() => { load(); }, []);

  return (
    <div>
      <div className="mb-6">
        <h2 className="text-2xl font-semibold text-slate-900">Inicio / Dashboard</h2>
        <p className="text-slate-500 mt-1">Resumen general del sistema de préstamos de vehículos.</p>
      </div>
      {error && <div className="mb-4 p-3 rounded bg-red-50 text-red-700 border border-red-200">{error}</div>}
      <div className="grid grid-cols-1 sm:grid-cols-2 xl:grid-cols-5 gap-4">
        <Card title="Total de clientes" value={String(stats?.totalClients ?? "—")} tone="text-slate-900" />
        <Card title="Préstamos activos" value={String(stats?.activeLoans ?? "—")} tone="text-brand-600" />
        <Card title="Total financiado" value={stats ? formatRD(stats.totalFinanced) : "—"} tone="text-slate-900" />
        <Card title="Total recibido" value={stats ? formatRD(stats.totalReceived) : "—"} tone="text-emerald-600" />
        <Card title="Saldos pendientes" value={stats ? formatRD(stats.totalPending) : "—"} tone="text-amber-600" />
      </div>

      <div className="mt-6 bg-white rounded-xl shadow-card border border-slate-200 p-6">
        <h3 className="font-semibold text-slate-900 mb-2">Bienvenido</h3>
        <p className="text-slate-600 text-sm leading-6">
          Use el menú lateral para administrar clientes, registrar préstamos con amortización francesa, registrar pagos y generar reportes imprimibles o exportables a PDF. Todos los datos se guardan localmente en SQLite y permanecen disponibles sin conexión a Internet.
        </p>
      </div>
    </div>
  );
}
