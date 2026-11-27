import { NavLink, Route, Routes, Navigate } from "react-router-dom";
import Dashboard from "./pages/Dashboard";
import Clients from "./pages/Clients";
import Loans from "./pages/Loans";
import Reports from "./pages/Reports";
import Settings from "./pages/Settings";

const nav = [
  { to: "/", label: "Inicio / Dashboard", icon: "?" },
  { to: "/clientes", label: "Clientes", icon: "??" },
  { to: "/prestamos", label: "Préstamos", icon: "??" },
  { to: "/reportes", label: "Reportes", icon: "??" },
  { to: "/configuracion", label: "Configuración", icon: "?" },
];

export default function App() {
  return (
    <div className="min-h-screen bg-slate-100 text-slate-800">
      <div className="flex min-h-screen">
        <aside className="no-print w-64 bg-brand-900 text-white flex flex-col shadow-xl">
          <div className="px-5 py-6 border-b border-white/10">
            <div className="text-xs uppercase tracking-[0.2em] text-blue-200">Sistema Financiero</div>
            <h1 className="mt-2 text-lg font-semibold leading-tight">Préstamos de Vehículos</h1>
          </div>
          <nav className="p-3 space-y-1 flex-1">
            {nav.map((item) => (
              <NavLink
                key={item.to}
                to={item.to}
                end={item.to === "/"}
                className={({ isActive }) =>
                  `flex items-center gap-3 px-3 py-2.5 rounded-lg text-sm transition ${
                    isActive ? "bg-white/15 text-white font-medium" : "text-blue-100 hover:bg-white/10"
                  }`
                }
              >
                <span className="w-5 text-center">{item.icon}</span>
                <span>{item.label}</span>
              </NavLink>
            ))}
          </nav>
          <div className="p-4 text-xs text-blue-200 border-t border-white/10">
            Moneda: RD$ (Peso Dominicano)
          </div>
        </aside>

        <main className="flex-1 min-w-0">
          <div className="p-6 md:p-8">
            <Routes>
              <Route path="/" element={<Dashboard />} />
              <Route path="/clientes" element={<Clients />} />
              <Route path="/prestamos" element={<Loans />} />
              <Route path="/reportes" element={<Reports />} />
              <Route path="/configuracion" element={<Settings />} />
              <Route path="*" element={<Navigate to="/" replace />} />
            </Routes>
          </div>
        </main>
      </div>
    </div>
  );
}
