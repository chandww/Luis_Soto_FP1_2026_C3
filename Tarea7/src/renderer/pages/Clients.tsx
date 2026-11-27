import { useEffect, useState } from "react";
import { formatDate } from "../lib/format";

type Client = { id: number; fullName: string; cedula: string; phone: string; address: string; createdAt: string };
const empty = { fullName: "", cedula: "", phone: "", address: "" };

export default function Clients() {
  const [clients, setClients] = useState<Client[]>([]);
  const [search, setSearch] = useState("");
  const [form, setForm] = useState(empty);
  const [editingId, setEditingId] = useState<number | null>(null);
  const [error, setError] = useState("");
  const [okMsg, setOkMsg] = useState("");

  const load = async (q = search) => {
    const res = await window.api.clients.list(q);
    if (res.ok) setClients(res.data as Client[]);
    else setError(res.error || "Error cargando clientes");
  };
  useEffect(() => { load(""); }, []);

  const submit = async (e: React.FormEvent) => {
    e.preventDefault(); setError(""); setOkMsg("");
    const res = editingId ? await window.api.clients.update(editingId, form) : await window.api.clients.create(form);
    if (res.ok) {
      setOkMsg(editingId ? "Cliente actualizado." : "Cliente registrado.");
      setForm(empty); setEditingId(null); load();
    } else setError(res.error || "Error guardando cliente");
  };

  const edit = (c: Client) => {
    setEditingId(c.id);
    setForm({ fullName: c.fullName, cedula: c.cedula, phone: c.phone, address: c.address });
    setError(""); setOkMsg("");
  };

  const del = async (id: number) => {
    if (!confirm("¿Eliminar este cliente?")) return;
    setError(""); setOkMsg("");
    const res = await window.api.clients.delete(id);
    if (res.ok) { setOkMsg("Cliente eliminado."); load(); }
    else setError(res.error || "No se pudo eliminar");
  };

  return (
    <div>
      <div className="mb-6">
        <h2 className="text-2xl font-semibold text-slate-900">Clientes</h2>
        <p className="text-slate-500 mt-1">Registre, modifique, elimine y consulte clientes.</p>
      </div>
      {error && <div className="mb-4 p-3 rounded bg-red-50 text-red-700 border border-red-200">{error}</div>}
      {okMsg && <div className="mb-4 p-3 rounded bg-emerald-50 text-emerald-700 border border-emerald-200">{okMsg}</div>}

      <div className="grid grid-cols-1 xl:grid-cols-3 gap-6">
        <form onSubmit={submit} className="bg-white rounded-xl shadow-card border border-slate-200 p-5 space-y-4">
          <h3 className="font-semibold">{editingId ? "Editar cliente" : "Nuevo cliente"}</h3>
          <div>
            <label className="block text-sm text-slate-600 mb-1">Nombre completo *</label>
            <input className="w-full border rounded-lg px-3 py-2" value={form.fullName} onChange={e => setForm({ ...form, fullName: e.target.value })} required />
          </div>
          <div>
            <label className="block text-sm text-slate-600 mb-1">Cédula *</label>
            <input className="w-full border rounded-lg px-3 py-2" value={form.cedula} onChange={e => setForm({ ...form, cedula: e.target.value })} required />
          </div>
          <div>
            <label className="block text-sm text-slate-600 mb-1">Teléfono</label>
            <input className="w-full border rounded-lg px-3 py-2" value={form.phone} onChange={e => setForm({ ...form, phone: e.target.value })} />
          </div>
          <div>
            <label className="block text-sm text-slate-600 mb-1">Dirección</label>
            <textarea className="w-full border rounded-lg px-3 py-2" rows={3} value={form.address} onChange={e => setForm({ ...form, address: e.target.value })} />
          </div>
          <div className="flex gap-2">
            <button type="submit" className="px-4 py-2 rounded-lg bg-brand-600 text-white hover:bg-brand-700">{editingId ? "Guardar cambios" : "Registrar cliente"}</button>
            {editingId && <button type="button" className="px-4 py-2 rounded-lg border" onClick={() => { setEditingId(null); setForm(empty); }}>Cancelar</button>}
          </div>
        </form>

        <div className="xl:col-span-2 bg-white rounded-xl shadow-card border border-slate-200 p-5">
          <div className="flex gap-2 mb-4">
            <input className="flex-1 border rounded-lg px-3 py-2" placeholder="Buscar por nombre o cédula..." value={search} onChange={e => setSearch(e.target.value)} onKeyDown={e => e.key === "Enter" && load()} />
            <button className="px-4 py-2 rounded-lg bg-slate-800 text-white" onClick={() => load()}>Buscar</button>
            <button className="px-4 py-2 rounded-lg border" onClick={() => { setSearch(""); load(""); }}>Limpiar</button>
          </div>
          <div className="overflow-auto">
            <table className="w-full text-sm">
              <thead className="bg-slate-50 text-slate-600">
                <tr>
                  <th className="text-left p-2">Nombre</th><th className="text-left p-2">Cédula</th><th className="text-left p-2">Teléfono</th><th className="text-left p-2">Registro</th><th className="p-2">Acciones</th>
                </tr>
              </thead>
              <tbody>
                {clients.map(c => (
                  <tr key={c.id} className="border-t">
                    <td className="p-2 font-medium">{c.fullName}</td>
                    <td className="p-2">{c.cedula}</td>
                    <td className="p-2">{c.phone || "-"}</td>
                    <td className="p-2">{formatDate(c.createdAt?.slice(0,10))}</td>
                    <td className="p-2 text-center whitespace-nowrap">
                      <button className="text-brand-600 mr-3" onClick={() => edit(c)}>Editar</button>
                      <button className="text-red-600" onClick={() => del(c.id)}>Eliminar</button>
                    </td>
                  </tr>
                ))}
                {clients.length === 0 && <tr><td className="p-4 text-slate-500" colSpan={5}>No hay clientes registrados.</td></tr>}
              </tbody>
            </table>
          </div>
        </div>
      </div>
    </div>
  );
}
