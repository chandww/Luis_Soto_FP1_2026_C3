/** @type {import('tailwindcss').Config} */
module.exports = {
  content: ["./index.html", "./src/renderer/**/*.{ts,tsx}"],
  theme: {
    extend: {
      colors: {
        brand: {
          50: "#eef7ff",
          100: "#d9ecff",
          500: "#1d6fd8",
          600: "#155ab3",
          700: "#11488f",
          900: "#0f2747",
        },
      },
      boxShadow: {
        card: "0 1px 3px rgba(15, 39, 71, 0.06), 0 8px 24px rgba(15, 39, 71, 0.04)",
      },
    },
  },
  plugins: [],
};
