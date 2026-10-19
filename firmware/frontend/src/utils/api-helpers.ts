const DEV_HOST = import.meta.env.VITE_DEV_HOST ?? window.location.hostname
const DEV_PORT = import.meta.env.VITE_DEV_PORT ?? window.location.port

export const isDev = import.meta.env.DEV;

export const PROTOCOL = window.location.protocol;
export const HOST = isDev ? String(DEV_HOST) : window.location.hostname;
export const PORT = isDev ? +DEV_PORT : +window.location.port;

export const ROOT_ORIGIN = `${PROTOCOL}//${HOST}`;

export const METADATA_API = `${ROOT_ORIGIN}/metadata`;

export const createCameraUrl = (port: number) => `${PROTOCOL}//${HOST}:${port}?t=${Date.now()}`;
