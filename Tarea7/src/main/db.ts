import initSqlJs, { Database as SqlJsDatabase, Statement } from "sql.js";
import fs from "fs";
import path from "path";
import { app } from "electron";

let db: SqlJsDatabase | null = null;
let dbPath = "";

export async function initDb(): Promise<SqlJsDatabase> {
  const dir = app.getPath("userData");
  fs.mkdirSync(dir, { recursive: true });
  dbPath = path.join(dir, "prestamos.db");
  const wasmPath = resolveWasm();
  const SQL = await initSqlJs({ locateFile: () => wasmPath });
  if (fs.existsSync(dbPath)) {
    const buf = fs.readFileSync(dbPath);
    db = new SQL.Database(new Uint8Array(buf));
  } else {
    db = new SQL.Database();
  }
  db.run("PRAGMA foreign_keys = ON;");
  migrate();
  persist();
  return db;
}

function resolveWasm(): string {
  // In dev/prod, sql.js wasm sits in node_modules/sql.js/dist
  const candidates = [
    path.join(app.getAppPath(), "node_modules", "sql.js", "dist", "sql-wasm.wasm"),
    path.join(process.resourcesPath || "", "sql-wasm.wasm"),
    path.join(__dirname, "../../node_modules/sql.js/dist/sql-wasm.wasm"),
  ];
  for (const c of candidates) if (c && fs.existsSync(c)) return c;
  // fallback - let sql.js try default
  return path.join(app.getAppPath(), "node_modules", "sql.js", "dist", "sql-wasm.wasm");
}

export function getDb(): SqlJsDatabase {
  if (!db) throw new Error("Database not initialized");
  return db;
}

export function persist() {
  if (!db || !dbPath) return;
  const data = db.export();
  fs.writeFileSync(dbPath, Buffer.from(data));
}

function migrate() {
  const d = getDb();
  d.run(`
    CREATE TABLE IF NOT EXISTS clients (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      full_name TEXT NOT NULL,
      cedula TEXT NOT NULL UNIQUE,
      phone TEXT NOT NULL DEFAULT '',
      address TEXT NOT NULL DEFAULT '',
      created_at TEXT NOT NULL DEFAULT (datetime('now','localtime'))
    );
    CREATE TABLE IF NOT EXISTS loans (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      client_id INTEGER NOT NULL,
      vehicle_brand TEXT NOT NULL,
      vehicle_model TEXT NOT NULL,
      vehicle_year INTEGER NOT NULL,
      vehicle_price REAL NOT NULL,
      down_payment REAL NOT NULL,
      financed_amount REAL NOT NULL,
      months INTEGER NOT NULL,
      annual_interest_rate REAL NOT NULL,
      monthly_interest_rate REAL NOT NULL,
      monthly_payment REAL NOT NULL,
      total_interest REAL NOT NULL,
      total_to_pay REAL NOT NULL,
      start_date TEXT NOT NULL,
      end_date TEXT NOT NULL,
      status TEXT NOT NULL DEFAULT 'active' CHECK(status IN ('active','paid')),
      created_at TEXT NOT NULL DEFAULT (datetime('now','localtime')),
      FOREIGN KEY (client_id) REFERENCES clients(id)
    );
    CREATE TABLE IF NOT EXISTS amortization (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      loan_id INTEGER NOT NULL,
      installment_number INTEGER NOT NULL,
      due_date TEXT NOT NULL,
      payment_amount REAL NOT NULL,
      principal_amount REAL NOT NULL,
      interest_amount REAL NOT NULL,
      remaining_balance REAL NOT NULL,
      paid INTEGER NOT NULL DEFAULT 0,
      paid_date TEXT,
      FOREIGN KEY (loan_id) REFERENCES loans(id) ON DELETE CASCADE,
      UNIQUE(loan_id, installment_number)
    );
    CREATE TABLE IF NOT EXISTS payments (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      loan_id INTEGER NOT NULL,
      amount REAL NOT NULL,
      payment_date TEXT NOT NULL,
      note TEXT,
      created_at TEXT NOT NULL DEFAULT (datetime('now','localtime')),
      FOREIGN KEY (loan_id) REFERENCES loans(id) ON DELETE CASCADE
    );
    CREATE INDEX IF NOT EXISTS idx_loans_client ON loans(client_id);
    CREATE INDEX IF NOT EXISTS idx_amort_loan ON amortization(loan_id);
    CREATE INDEX IF NOT EXISTS idx_payments_loan ON payments(loan_id);
  `);
}

export function all<T = any>(sql: string, params: any[] = []): T[] {
  const stmt = getDb().prepare(sql);
  stmt.bind(params);
  const rows: T[] = [];
  while (stmt.step()) rows.push(stmt.getAsObject() as T);
  stmt.free();
  return rows;
}

export function get<T = any>(sql: string, params: any[] = []): T | undefined {
  return all<T>(sql, params)[0];
}

export function run(sql: string, params: any[] = []) {
  getDb().run(sql, params);
  persist();
}

export function transaction<T>(fn: () => T): T {
  const d = getDb();
  d.run("BEGIN");
  try {
    const res = fn();
    d.run("COMMIT");
    persist();
    return res;
  } catch (e) {
    d.run("ROLLBACK");
    throw e;
  }
}

export function lastInsertRowId(): number {
  const row = get("SELECT last_insert_rowid() as id");
  return Number(row?.id ?? 0);
}
