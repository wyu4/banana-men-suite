/** @type {import('tailwindcss').Config} */
export default {
  content: ["./index.html", "./src/**/*.{js,ts,jsx,tsx}"],
  theme: {
    extend: {
      colors: {
        bg: "var(--bg)",
        card: "var(--card)",
        border: "var(--border)",
        text: "var(--text)",
        ok: "var(--ok)",
        warn: "var(--warn)",
        err: "var(--err)",
      },
    },
  },
  plugins: [],
};
