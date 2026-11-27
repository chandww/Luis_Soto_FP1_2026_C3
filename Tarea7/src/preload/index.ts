import { contextBridge, ipcRenderer } from "electron";

const api = {
  clients: {
    list: (search?: string) => ipcRenderer.invoke("clients:list", search),
    get: (id: number) => ipcRenderer.invoke("clients:get", id),
    create: (input: any) => ipcRenderer.invoke("clients:create", input),
    update: (id: number, input: any) => ipcRenderer.invoke("clients:update", id, input),
    delete: (id: number) => ipcRenderer.invoke("clients:delete", id),
  },
  loans: {
    list: (filter?: any) => ipcRenderer.invoke("loans:list", filter),
    get: (id: number) => ipcRenderer.invoke("loans:get", id),
    create: (input: any) => ipcRenderer.invoke("loans:create", input),
    delete: (id: number) => ipcRenderer.invoke("loans:delete", id),
    amortization: (loanId: number) => ipcRenderer.invoke("loans:amortization", loanId),
  },
  payments: {
    list: (loanId: number) => ipcRenderer.invoke("payments:list", loanId),
    create: (input: any) => ipcRenderer.invoke("payments:create", input),
  },
  dashboard: {
    stats: () => ipcRenderer.invoke("dashboard:stats"),
  },
  reports: {
    loans: () => ipcRenderer.invoke("reports:loans"),
    exportPdf: (payload: { title: string; html: string; suggestedName: string }) =>
      ipcRenderer.invoke("reports:export-pdf", payload),
  },
};

contextBridge.exposeInMainWorld("api", api);

export type Api = typeof api;
