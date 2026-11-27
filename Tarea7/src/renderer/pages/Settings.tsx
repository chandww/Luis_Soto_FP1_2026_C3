export default function Settings() {
  return (
    <div>
      <div className="mb-6">
        <h2 className="text-2xl font-semibold text-slate-900">Configuración</h2>
        <p className="text-slate-500 mt-1">Información del sistema y parámetros operativos.</p>
      </div>
      <div className="bg-white rounded-xl shadow-card border border-slate-200 p-6 max-w-3xl space-y-4">
        <div>
          <h3 className="font-semibold mb-1">Sistema</h3>
          <p className="text-sm text-slate-600">Sistema de Gestión de Préstamos de Vehículos - aplicación de escritorio para Windows.</p>
        </div>
        <div className="grid grid-cols-1 sm:grid-cols-2 gap-4 text-sm">
          <div className="bg-slate-50 rounded-lg p-4"><div className="text-slate-500">Moneda</div><div className="font-medium">Peso dominicano (RD$)</div></div>
          <div className="bg-slate-50 rounded-lg p-4"><div className="text-slate-500">Amortización</div><div className="font-medium">Sistema francés (cuota fija)</div></div>
          <div className="bg-slate-50 rounded-lg p-4"><div className="text-slate-500">Almacenamiento</div><div className="font-medium">SQLite local (sin Internet)</div></div>
          <div className="bg-slate-50 rounded-lg p-4"><div className="text-slate-500">Respaldo de datos</div><div className="font-medium">Archivo prestamos.db en userData de la app</div></div>
        </div>
        <div className="text-sm text-slate-600 border-t pt-4">
          <p><b>Nota de seguridad:</b> Los clientes con préstamos registrados y los préstamos con pagos registrados no se eliminan para preservar el historial financiero. La base de datos usa claves foráneas y transacciones para mantener integridad.</p>
        </div>
      </div>
    </div>
  );
}
