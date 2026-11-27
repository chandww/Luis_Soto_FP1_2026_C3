# Sistema de Gestión de Préstamos de Vehículos

Aplicación de escritorio para Windows construida con **Electron + React + TypeScript + SQLite (sql.js)** y **Tailwind CSS**. Funciona sin conexión a Internet y guarda los datos localmente en el directorio `userData` de Electron (`prestamos.db`).

## Funcionalidades

- **Clientes**: registrar, editar, eliminar (solo si no tienen préstamos), listar y buscar por nombre/cédula.
- **Préstamos**: registro asociado a cliente, cálculo automático con amortización francesa, generación de tabla completa.
- **Pagos**: registro de pagos por préstamo, actualización de saldo/estado (activo/pagado).
- **Reportes**: reporte general, reporte por cliente, tabla de amortización; impresión y exportación a PDF.
- **Dashboard**: totales de clientes, préstamos activos, financiado, recibido y saldos pendientes.
- **Moneda**: RD$ en todo el sistema.

## Fórmula (Amortización Francesa)

`Cuota = P × [i(1+i)^n] / [(1+i)^n - 1]`

- `P`: capital financiado (precio - inicial)
- `i`: tasa mensual decimal (anual / 12 / 100)
- `n`: meses
- Si interés anual es 0%, cuota = `P / n`.

## Requisitos

- Node.js LTS (probado con Node 26 / npm 11)
- Windows (desarrollo y ejecución objetivo)

## Instalación

```powershell
npm install
```

## Ejecución en desarrollo

```powershell
npm run dev
```

Esto levanta Vite (renderer), compila el proceso principal en watch y abre Electron.

## Build de producción

```powershell
npm run build
npm run start
```

## Estructura

- `src/main` - proceso principal Electron, SQLite/sql.js, IPC, exportación PDF
- `src/preload` - puente seguro `contextBridge`
- `src/renderer` - React UI (Dashboard, Clientes, Préstamos, Reportes, Configuración)
- `src/shared` - tipos y cálculos financieros compartidos

## Notas de seguridad e integridad

- SQLite con `foreign_keys = ON`.
- Transacciones para creación de préstamos/pagos.
- No se eliminan clientes con préstamos ni préstamos con pagos para preservar historial financiero.
- Datos persistidos localmente en `prestamos.db`.
