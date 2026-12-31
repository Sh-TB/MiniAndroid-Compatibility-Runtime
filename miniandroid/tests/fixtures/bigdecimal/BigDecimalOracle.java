// BigDecimalOracle.java — OpenJDK truth table for the MiniAndroid
// java.math.BigDecimal law (src/dex/bigdecimal_law.h + the bridge arm in
// dalvik_bridge_domain_app_runtime_p4.cpp).
//
// WHAT THIS IS
//   A tiny expression DSL (same grammar the C++ battery
//   tests/bigdecimal_law_test.cpp evaluates through the bridge) that this
//   program evaluates with the REAL java.math classes and prints as TSV:
//
//       id <TAB> expression <TAB> expected
//
//   Expected column:
//     BigDecimal / BigInteger / MathContext result → toString()
//     double → Double.toString, float → Float.toString, int/long/boolean → text
//     RoundingMode → NAME:ordinal
//     a thrown exception → EXCEPTION|<simple class name>|<getMessage()>
//   Lines starting with '#' are comments (ignored by the C++ test).
//
// HOW TO (RE)GENERATE (javac is NOT required — Java 11+ source launcher):
//   { echo "# java -version:"; java -version 2>&1 | sed 's/^/#   /'; \
//     java tests/fixtures/bigdecimal/BigDecimalOracle.java; } \
//        > tests/fixtures/bigdecimal/oracle.tsv
//   No .class files are produced.  The JDK identity is recorded twice: the
//   '# java -version:' lines come from the shell (the literal version text)
//   and the '# oracle:' line is printed by the program itself from system
//   properties, so a bare `java BigDecimalOracle.java` run stays identifiable.
//
// DSL
//   literals   7 | -3            → new BigDecimal(int)
//              5L                → new BigDecimal(long)
//              1.10 | 1e-9       → new BigDecimal("<text as written>")
//              "1_000"           → new BigDecimal(String) — any text, may be invalid
//              d(1.1)            → new BigDecimal(double)      (exact binary value)
//              d(NaN|INF|-INF|-0.0|0.0)
//              vd(0.1)           → BigDecimal.valueOf(double)  (Double.toString text)
//              vl(5)             → BigDecimal.valueOf(long)
//              vl2(5;2)          → BigDecimal.valueOf(long, int)
//   constants  ZERO ONE TEN      → BigDecimal.ZERO / ONE / TEN
//              mcU D32 D64 D128  → MathContext.UNLIMITED / DECIMAL32 / 64 / 128
//   MathContext  mc(p;MODE) → new MathContext(p, RoundingMode.MODE)
//                mc(p)      → new MathContext(p)          (HALF_UP)
//                mcs("7 HALF_EVEN") → new MathContext(String)
//   modes      UP DOWN CEILING FLOOR HALF_UP HALF_DOWN HALF_EVEN UNNECESSARY
//   constructors with a MathContext
//                newd(1.1;mc) newl(5;mc) newi(5;mc) news("1.5";mc)
//   instance ops (receiver first; a;b are BigDecimal expressions)
//     add sub mul            addmc submc mulmc (…;mc)
//     div (exact)  divs(a;b;scale;MODE)  divmc(a;b;mc)  diviv (divideToIntegralValue)
//     rem (remainder)  pow(a;n)  powmc(a;n;mc)  sqrt(a;mc)  round(a;mc)
//     setscale(a;n)  setscalem(a;n;MODE)
//     scale precision signum unscaled  intv intexact longv longexact dbl flt
//     neg negmc abs absmc plus   (the JDK has no BigDecimal.minus())
//     cmp eq hash max min mpl(movePointLeft) mpr(movePointRight) stz(stripTrailingZeros)
//     tostr plain(toPlainString)
//   MathContext ops  mcprec mcrmode mctostr mceq mchash
//   RoundingMode ops rmval("HALF_UP") → RoundingMode.valueOf(String)
//
//   A BigDecimal-valued expression is rendered with toString().
import java.math.BigDecimal;
import java.math.BigInteger;
import java.math.MathContext;
import java.math.RoundingMode;

public class BigDecimalOracle {

    // ── tokenizer ────────────────────────────────────────────────────────
    static final class Parser {
        final String s;
        int i = 0;
        Parser(String s) { this.s = s; }
        void ws() { while (i < s.length() && Character.isWhitespace(s.charAt(i))) i++; }
        boolean eat(char c) { ws(); if (i < s.length() && s.charAt(i) == c) { i++; return true; } return false; }
        void expect(char c) {
            ws();
            if (i >= s.length() || s.charAt(i) != c)
                throw new IllegalStateException("DSL: expected '" + c + "' at " + i + " in " + s);
            i++;
        }
        boolean end() { ws(); return i >= s.length(); }
        String ident() {
            ws();
            int st = i;
            if (i < s.length() && s.charAt(i) == '-' && i + 1 < s.length()
                    && Character.isLetter(s.charAt(i + 1))) i++;   // "-INF"
            if (i < s.length() && (Character.isLetterOrDigit(s.charAt(i)) || s.charAt(i) == '_')) {
                while (i < s.length() && (Character.isLetterOrDigit(s.charAt(i)) || s.charAt(i) == '_')) i++;
                return s.substring(st, i);
            }
            return null;
        }
        // A numeric token exactly as written: [-+]?digits[.digits][e[+-]digits][L]
        String number() {
            ws();
            int st = i;
            if (i < s.length() && (s.charAt(i) == '-' || s.charAt(i) == '+')) i++;
            while (i < s.length() && Character.isDigit(s.charAt(i))) i++;
            if (i < s.length() && s.charAt(i) == '.') {
                i++;
                while (i < s.length() && Character.isDigit(s.charAt(i))) i++;
            }
            if (i < s.length() && (s.charAt(i) == 'e' || s.charAt(i) == 'E')) {
                int save = i;
                i++;
                if (i < s.length() && (s.charAt(i) == '-' || s.charAt(i) == '+')) i++;
                boolean digits = false;
                while (i < s.length() && Character.isDigit(s.charAt(i))) { i++; digits = true; }
                if (!digits) i = save;
            }
            if (i < s.length() && s.charAt(i) == 'L') i++;
            if (i == st) throw new IllegalStateException("DSL: number expected at " + st + " in " + s);
            return s.substring(st, i);
        }
        String string() {
            ws();
            if (i >= s.length() || s.charAt(i) != '"')
                throw new IllegalStateException("DSL: string expected at " + i + " in " + s);
            i++;
            int st = i;
            while (i < s.length() && s.charAt(i) != '"') i++;
            if (i >= s.length()) throw new IllegalStateException("DSL: unterminated string in " + s);
            String r = s.substring(st, i);
            i++;
            return r;
        }
    }

    static boolean isIntToken(String t) {
        return t.indexOf('.') < 0 && t.indexOf('e') < 0 && t.indexOf('E') < 0 && !t.endsWith("L");
    }
    static boolean isLongToken(String t) { return t.endsWith("L"); }

    // ── evaluator over the REAL java.math classes ───────────────────────
    static Object eval(Parser p) {
        p.ws();
        char c = p.i < p.s.length() ? p.s.charAt(p.i) : '\0';
        if (c == '-' || c == '+' || c == '.' || (c >= '0' && c <= '9')) {
            String t = p.number();
            if (isLongToken(t)) return new BigDecimal(Long.parseLong(t.substring(0, t.length() - 1)));
            if (isIntToken(t)) return new BigDecimal(Integer.parseInt(t));
            return new BigDecimal(t);                      // exact text → scale preserved
        }
        if (c == '"') return p.string();                        // raw String
        String id = p.ident();
        if (id == null) throw new IllegalStateException("DSL: term expected at " + p.i + " in " + p.s);
        if (!p.eat('(')) return constOrError(id, p);
        // d(...) / vd(...) take ONE double literal (number or special name)
        if (id.equals("d") || id.equals("vd")) {
            p.ws();
            double d;
            char k = p.i < p.s.length() ? p.s.charAt(p.i) : '\0';
            char k1 = p.i + 1 < p.s.length() ? p.s.charAt(p.i + 1) : '\0';
            boolean numeric = (k >= '0' && k <= '9') ||
                    ((k == '-' || k == '+') && (k1 >= '0' && k1 <= '9'));
            if (numeric) {
                d = Double.parseDouble(p.number());
            } else {
                String nm = p.ident();
                if (nm == null) throw new IllegalStateException("DSL: double literal expected in " + p.s);
                d = specialDouble(nm);
            }
            p.expect(')');
            return id.equals("d") ? new BigDecimal(d) : BigDecimal.valueOf(d);
        }
        // call
        java.util.ArrayList<Object> a = new java.util.ArrayList<>();
        if (!p.eat(')')) {
            while (true) {
                a.add(eval(p));
                if (p.eat(';')) continue;
                p.expect(')');
                break;
            }
        }
        return apply(id, a, p);
    }

    static Object constOrError(String id, Parser p) {
        switch (id) {
            case "ZERO": return BigDecimal.ZERO;
            case "ONE": return BigDecimal.ONE;
            case "TEN": return BigDecimal.TEN;
            case "mcU": return MathContext.UNLIMITED;
            case "D32": return MathContext.DECIMAL32;
            case "D64": return MathContext.DECIMAL64;
            case "D128": return MathContext.DECIMAL128;
            case "UP": return RoundingMode.UP;
            case "DOWN": return RoundingMode.DOWN;
            case "CEILING": return RoundingMode.CEILING;
            case "FLOOR": return RoundingMode.FLOOR;
            case "HALF_UP": return RoundingMode.HALF_UP;
            case "HALF_DOWN": return RoundingMode.HALF_DOWN;
            case "HALF_EVEN": return RoundingMode.HALF_EVEN;
            case "UNNECESSARY": return RoundingMode.UNNECESSARY;
            default:
                throw new IllegalStateException("DSL: unknown term '" + id + "' in " + p.s);
        }
    }

    static BigDecimal bd(Object o) {
        if (o instanceof BigDecimal) return (BigDecimal) o;
        if (o instanceof String) return new BigDecimal((String) o);
        throw new IllegalStateException("DSL: BigDecimal expected, got " + o);
    }
    static MathContext mc(Object o) {
        if (!(o instanceof MathContext)) throw new IllegalStateException("DSL: MathContext expected, got " + o);
        return (MathContext) o;
    }
    static int iv(Object o) {
        if (o instanceof Integer) return (Integer) o;
        if (o instanceof BigDecimal) return ((BigDecimal) o).intValueExact();
        throw new IllegalStateException("DSL: int expected, got " + o);
    }
    static double dblOf(Parser p, Object o) {
        if (o instanceof Double) return (Double) o;
        if (o instanceof BigDecimal) return Double.parseDouble(((BigDecimal) o).toString());
        throw new IllegalStateException("DSL: double literal expected in " + p.s);
    }
    static double specialDouble(String name) {
        switch (name) {
            case "NaN": return Double.NaN;
            case "INF": return Double.POSITIVE_INFINITY;
            case "-INF": return Double.NEGATIVE_INFINITY;
            case "-0.0": return -0.0d;
            case "0.0": return 0.0d;
            default: throw new IllegalStateException("DSL: unknown double " + name);
        }
    }

    static Object apply(String f, java.util.ArrayList<Object> a, Parser p) {
        switch (f) {
            // ── literals ──
            case "vl": return BigDecimal.valueOf(longOf(a.get(0)));
            case "vl2": return BigDecimal.valueOf(longOf(a.get(0)), iv(a.get(1)));
            // ── MathContext ──
            case "mc": {
                if (a.size() == 1) return new MathContext(iv(a.get(0)));
                return new MathContext(iv(a.get(0)), modeOf(a.get(1)));
            }
            case "mcs": return new MathContext((String) a.get(0));
            case "mcprec": return mc(a.get(0)).getPrecision();
            case "mcrmode": return new Text(rmName(mc(a.get(0)).getRoundingMode()));
            case "mctostr": return new Text(mc(a.get(0)).toString());
            case "mceq": return mc(a.get(0)).equals(mc(a.get(1)));
            case "mchash": return mc(a.get(0)).hashCode();
            case "rmval": {
                RoundingMode r = RoundingMode.valueOf((String) a.get(0));
                return new Text(rmName(r) + ":" + r.ordinal());
            }
            // ── constructors with MathContext ──
            case "news": return new BigDecimal((String) a.get(0), mc(a.get(1)));
            // newd/newl/newi literals arrive as text-preserving BigDecimals: the
            // text is re-parsed with the primitive parser (same bits the C++
            // side gets from the same token text).
            case "newd": return new BigDecimal(dblOf(p, a.get(0)), mc(a.get(1)));
            case "newl": return new BigDecimal(longOf(a.get(0)), mc(a.get(1)));
            case "newi": return new BigDecimal(intOf(a.get(0)), mc(a.get(1)));
            // ── arithmetic ──
            case "add": return bd(a.get(0)).add(bd(a.get(1)));
            case "sub": return bd(a.get(0)).subtract(bd(a.get(1)));
            case "mul": return bd(a.get(0)).multiply(bd(a.get(1)));
            case "addmc": return bd(a.get(0)).add(bd(a.get(1)), mc(a.get(2)));
            case "submc": return bd(a.get(0)).subtract(bd(a.get(1)), mc(a.get(2)));
            case "mulmc": return bd(a.get(0)).multiply(bd(a.get(1)), mc(a.get(2)));
            case "div": return bd(a.get(0)).divide(bd(a.get(1)));
            case "divs": return bd(a.get(0)).divide(bd(a.get(1)), iv(a.get(2)), modeOf(a.get(3)));
            case "divmc": return bd(a.get(0)).divide(bd(a.get(1)), mc(a.get(2)));
            case "diviv": return bd(a.get(0)).divideToIntegralValue(bd(a.get(1)));
            case "rem": return bd(a.get(0)).remainder(bd(a.get(1)));
            case "pow": return bd(a.get(0)).pow(iv(a.get(1)));
            case "powmc": return bd(a.get(0)).pow(iv(a.get(1)), mc(a.get(2)));
            case "sqrt": return bd(a.get(0)).sqrt(mc(a.get(1)));
            case "round": return bd(a.get(0)).round(mc(a.get(1)));
            case "setscale": return bd(a.get(0)).setScale(iv(a.get(1)));
            case "setscalem": return bd(a.get(0)).setScale(iv(a.get(1)), modeOf(a.get(2)));
            // ── accessors / conversions ──
            case "scale": return bd(a.get(0)).scale();
            case "precision": return bd(a.get(0)).precision();
            case "signum": return bd(a.get(0)).signum();
            case "unscaled": return bd(a.get(0)).unscaledValue();
            case "intv": return bd(a.get(0)).intValue();
            case "intexact": return bd(a.get(0)).intValueExact();
            case "longv": return bd(a.get(0)).longValue();
            case "longexact": return bd(a.get(0)).longValueExact();
            case "dbl": return bd(a.get(0)).doubleValue();
            case "flt": return bd(a.get(0)).floatValue();
            case "neg": return bd(a.get(0)).negate();
            case "negmc": return bd(a.get(0)).negate(mc(a.get(1)));
            case "abs": return bd(a.get(0)).abs();
            case "absmc": return bd(a.get(0)).abs(mc(a.get(1)));
            case "plus": return bd(a.get(0)).plus();
            case "cmp": return bd(a.get(0)).compareTo(bd(a.get(1)));
            case "eq": return bd(a.get(0)).equals(bd(a.get(1)));
            case "hash": return bd(a.get(0)).hashCode();
            case "max": return bd(a.get(0)).max(bd(a.get(1)));
            case "min": return bd(a.get(0)).min(bd(a.get(1)));
            case "mpl": return bd(a.get(0)).movePointLeft(iv(a.get(1)));
            case "mpr": return bd(a.get(0)).movePointRight(iv(a.get(1)));
            case "stz": return bd(a.get(0)).stripTrailingZeros();
            case "tostr": return new Text(bd(a.get(0)).toString());
            case "plain": return new Text(bd(a.get(0)).toPlainString());
            default:
                throw new IllegalStateException("DSL: unknown function '" + f + "' in " + p.s);
        }
    }

    static long longOf(Object o) {
        if (o instanceof Long) return (Long) o;
        if (o instanceof BigDecimal) return ((BigDecimal) o).longValueExact();
        throw new IllegalStateException("DSL: long literal expected, got " + o);
    }
    static int intOf(Object o) {
        if (o instanceof Integer) return (Integer) o;
        if (o instanceof BigDecimal) return ((BigDecimal) o).intValueExact();
        throw new IllegalStateException("DSL: int literal expected, got " + o);
    }
    static String rmName(RoundingMode r) { return r.name(); }
    static RoundingMode modeOf(Object o) {
        if (!(o instanceof RoundingMode)) throw new IllegalStateException("DSL: mode expected, got " + o);
        return (RoundingMode) o;
    }

    // String-valued DSL results (tostr/plain/mctostr/mcrmode/rmval) are
    // wrapped so run() does not treat them as a top-level BigDecimal(String).
    static final class Text { final String s; Text(String s) { this.s = s; } }

    static String render(Object v) {
        if (v instanceof Text) return ((Text) v).s;
        if (v instanceof BigDecimal) return v.toString();
        if (v instanceof BigInteger) return v.toString();
        if (v instanceof MathContext) return v.toString();
        if (v instanceof Double) return Double.toString((Double) v);
        if (v instanceof Float) return Float.toString((Float) v);
        return String.valueOf(v);        // Integer / Long / Boolean
    }

    static String run(String expr) {
        try {
            Object v = eval(new Parser(expr));
            if (v instanceof String) v = new BigDecimal((String) v);   // top-level "text" = BigDecimal(String)
            return render(v);
        } catch (RuntimeException e) {
            return "EXCEPTION|" + e.getClass().getSimpleName() + "|" + e.getMessage();
        }
    }

    // ── the row list ─────────────────────────────────────────────────────
    // Each entry: {expression, note}.  A leading '#' note prints a comment.
    static final String[][] ROWS = {
        {"#", "── constructors: String ──"},
        {"\"1.10\"", "scale preserved from text"},
        {"\"-0.5\"", ""},
        {"\"+5\"", "leading plus is legal (OpenJDK regex [+-]?)"},
        {"\"0.00001\"", ""},
        {"\"1E+10\"", ""},
        {"\"1.2345E-3\"", ""},
        {"\"1e2\"", ""},
        {"\"-1.5E+3\"", ""},
        {".5", "no leading integer digit"},
        {"\"5.\"", "trailing point, no fraction"},
        {"\"0\"", ""},
        {"\"0.0\"", ""},
        {"\"-0.0\"", "BigDecimal has no negative zero"},
        {"\"00.500\"", "leading zeros collapse, trailing zeros keep scale"},
        {"\"1_000\"", "underscore is invalid → NumberFormatException"},
        {"\"\"", "empty → NumberFormatException"},
        {"\" 1\"", "leading whitespace is NOT trimmed"},
        {"\"1 \"", "trailing whitespace"},
        {"\"abc\"", ""},
        {"\"1..5\"", ""},
        {"\"1e\"", ""},
        {"\"1e+\"", ""},
        {"\"--1\"", ""},
        {"\"1,5\"", ""},
        {"\"Infinity\"", ""},
        {"\"NaN\"", ""},
        {"\".\"", ""},
        {"\"+\"", ""},
        {"\"-\"", ""},
        {"\"1E+2000000000\"", "scale = -2000000000 fits int"},
        {"\"1E-2000000000\"", "scale = 2000000000 fits int"},
        {"\"1E+2147483648\"", "exponent does not fit the scale → exception"},
        {"\"1E-2147483649\"", ""},
        {"\"123456789012345678901234567890.123456789\"", "39 digits"},
        {"\"0.000000000000000000000000001\"", "scale 27"},
        {"#", "── constructors: int / long / double ──"},
        {"7", "new BigDecimal(int)"},
        {"-3", ""},
        {"0", ""},
        {"2147483647", "Integer.MAX_VALUE"},
        {"-2147483648", "Integer.MIN_VALUE"},
        {"9223372036854775807L", "Long.MAX_VALUE"},
        {"-9223372036854775808L", "Long.MIN_VALUE"},
        {"1000000000000L", ""},
        {"d(1.1)", "new BigDecimal(double) = EXACT binary value"},
        {"d(0.1)", ""},
        {"d(0.5)", "exactly representable"},
        {"d(100000)", ""},
        {"d(1e21)", ""},
        {"d(1e-9)", ""},
        {"d(-0.0)", "negative zero double → BigDecimal 0 (scale 0)"},
        {"d(4.9e-324)", "minimum subnormal: 751 significant digits"},
        {"d(1.7976931348623157e308)", "Double.MAX_VALUE exact expansion"},
        {"d(0.0)", ""},
        {"d(NaN)", "→ NumberFormatException"},
        {"d(INF)", ""},
        {"d(-INF)", ""},
        {"#", "── constructors with MathContext ──"},
        {"newd(1.1;mc(3;HALF_UP))", ""},
        {"newd(1.1;mcU)", "UNLIMITED → same as plain double ctor"},
        {"newd(0.1;D32)", "DECIMAL32 pins the FLOAT 0.1f value"},
        {"newd(2.5;mc(1;UNNECESSARY))", ""},
        {"newd(2.5;mc(1;HALF_UP))", ""},
        {"newl(1234567890123456789L;mc(5;HALF_UP))", ""},
        {"newl(1234567890123456789L;mcU)", ""},
        {"newi(123456;mc(3;HALF_UP))", ""},
        {"newi(123456;mc(3;CEILING))", ""},
        {"newi(7;mcU)", ""},
        {"news(\"1.2345\";mc(3;HALF_UP))", ""},
        {"news(\"12345\";mc(3;CEILING))", ""},
        {"news(\"1.5\";mc(1))", "MathContext(int) is HALF_UP"},
        {"news(\"1.5\";mc(1;UNNECESSARY))", ""},
        {"news(\"1_000\";mc(5))", "string is validated before rounding"},
        {"news(\"-1.2345\";mc(2;FLOOR))", ""},
        {"news(\"100\";mc(2;HALF_UP))", ""},
        {"#", "── valueOf / constants ──"},
        {"vl(5)", "valueOf(long)"},
        {"vl(-5)", ""},
        {"vl(0)", ""},
        {"vl2(5;2)", "valueOf(long, int)"},
        {"vl2(-5;-2)", ""},
        {"vl2(100;0)", ""},
        {"vd(0.1)", "valueOf(double) goes through Double.toString"},
        {"vd(1e-9)", ""},
        {"vd(1e5)", ""},
        {"vd(1e7)", ""},
        {"vd(1e21)", ""},
        {"vd(1.2345e-10)", ""},
        {"vd(-0.0)", ""},
        {"vd(NaN)", ""},
        {"vd(INF)", ""},
        {"vd(-INF)", ""},
        {"vd(0.5)", ""},
        {"vd(1.0)", ""},
        {"vd(100000)", ""},
        {"ZERO", ""},
        {"ONE", ""},
        {"TEN", ""},
        {"#", "── add ──"},
        {"add(1.10;2.5)", ""},
        {"add(-1.10;2.5)", ""},
        {"add(0.1;0.2)", "exactly 0.3"},
        {"add(\"1E+10\";1)", ""},
        {"add(123456789.123456789;987654321.987654321)", "scale-9 carry"},
        {"add(1.5;-1.5)", "0.0 keeps scale 1"},
        {"addmc(1.10;2.5;mc(3;HALF_UP))", ""},
        {"addmc(999;1;mc(3;HALF_UP))", "overflow of precision → 1.00E+3"},
        {"add(0.0;0.0)", ""},
        {"add(7;0.000000000000000000001)", ""},
        {"add(ZERO;ONE)", ""},
        {"mul(TEN;TEN)", ""},
        {"addmc(0.0000009;0.0000001;mc(1;HALF_UP))", "0.0000010 preferred scale"},
        {"addmc(\"0.90\";\"0.10\";mc(1;HALF_UP))", ""},
        {"#", "── subtract ──"},
        {"sub(1.10;2.5)", ""},
        {"sub(2.5;1.10)", ""},
        {"sub(1;1.000)", "0.000"},
        {"sub(1;0.3)", "0.7"},
        {"submc(1.005;1;mc(1;HALF_UP))", ""},
        {"submc(1;0.005;mc(1;HALF_UP))", ""},
        {"#", "── multiply ──"},
        {"mul(1.10;2.5)", ""},
        {"mul(-1.10;2.5)", ""},
        {"mul(1.5;0.1)", ""},
        {"mul(\"1E+10\";\"1E-10\")", "scale 0"},
        {"mul(0.333;3)", ""},
        {"mul(1.23456789;9.87654321)", "18 digits"},
        {"mul(0.0;-5)", ""},
        {"mulmc(1.10;2.5;mc(2;HALF_UP))", ""},
        {"mulmc(5;5;mc(2;HALF_UP))", ""},
        {"mulmc(5.0;5.0;mc(2;HALF_UP))", "trailing zeros stripped down to the preferred scale"},
        {"mulmc(9.99;5;mc(2;HALF_UP))", ""},
        {"#", "── divide exact ──"},
        {"div(3;2)", ""},
        {"div(1;8)", "terminating fraction → scale grows"},
        {"div(10;4)", ""},
        {"div(1;16)", ""},
        {"div(3;24)", "gcd cancels to 1/8"},
        {"div(1;20)", ""},
        {"div(1;25)", ""},
        {"div(1;40)", ""},
        {"div(100;10)", "preferred scale 0 → 10"},
        {"div(\"1.00\";\"0.4\")", ""},
        {"div(7;1)", ""},
        {"div(\"2.0\";\"2\")", "preferred scale 1"},
        {"div(\"1E+2\";\"8\")", ""},
        {"div(0;5)", ""},
        {"div(\"0.00\";\"5\")", ""},
        {"div(-7;2)", ""},
        {"div(7;-2)", ""},
        {"div(1000;8)", ""},
        {"div(-3;24)", ""},
        {"#", "── divide non-terminating / by zero ──"},
        {"div(1;3)", "the exact JDK text"},
        {"div(1;7)", ""},
        {"div(10;3)", ""},
        {"div(2;6)", ""},
        {"div(-1;3)", ""},
        {"div(1;0)", "Division by zero"},
        {"div(1;0.0)", ""},
        {"divs(1;0;2;HALF_UP)", ""},
        {"divmc(1;0;mc(5;HALF_UP))", ""},
        {"diviv(1;0)", ""},
        {"rem(1;0)", ""},
        {"div(0;0)", ""},
        {"#", "── divide(scale, mode): all 8 modes ──"},
        {"divs(1;3;2;UP)", ""},
        {"divs(1;3;2;DOWN)", ""},
        {"divs(1;3;2;CEILING)", ""},
        {"divs(1;3;2;FLOOR)", ""},
        {"divs(1;3;2;HALF_UP)", ""},
        {"divs(1;3;2;HALF_DOWN)", ""},
        {"divs(1;3;2;HALF_EVEN)", ""},
        {"divs(1;3;2;UNNECESSARY)", "→ Rounding necessary"},
        {"divs(-1;3;2;UP)", ""},
        {"divs(-1;3;2;DOWN)", ""},
        {"divs(-1;3;2;CEILING)", ""},
        {"divs(-1;3;2;FLOOR)", ""},
        {"divs(-1;3;2;HALF_UP)", ""},
        {"divs(-1;3;2;HALF_EVEN)", ""},
        {"divs(5;2;0;HALF_EVEN)", ""},
        {"divs(5;2;0;HALF_UP)", ""},
        {"divs(5;2;0;HALF_DOWN)", ""},
        {"divs(11;2;0;HALF_EVEN)", ""},
        {"divs(2.5;1;0;UP)", ""},
        {"divs(-2.5;1;0;UP)", ""},
        {"divs(2.5;1;0;DOWN)", ""},
        {"divs(2.5;1;0;CEILING)", ""},
        {"divs(-2.5;1;0;CEILING)", ""},
        {"divs(2.5;1;0;FLOOR)", ""},
        {"divs(-2.5;1;0;FLOOR)", ""},
        {"divs(1;3;5;HALF_UP)", ""},
        {"divs(1;2;5;HALF_UP)", "requested scale is kept (0.50000)"},
        {"divs(100;10;5;HALF_UP)", ""},
        {"divs(1;8;1;HALF_UP)", ""},
        {"divs(1;8;2;HALF_UP)", ""},
        {"divs(1;8;2;UNNECESSARY)", ""},
        {"divs(1;8;3;UNNECESSARY)", ""},
        {"divs(10;1;-1;HALF_UP)", "negative scale"},
        {"divs(15;1;-1;HALF_UP)", ""},
        {"divs(25;1;-1;HALF_EVEN)", ""},
        {"divs(123.456;1;1;FLOOR)", ""},
        {"divs(0.05;1;1;HALF_UP)", ""},
        {"divs(0.15;1;1;HALF_UP)", ""},
        {"divs(0.15;1;1;HALF_DOWN)", ""},
        {"divs(0.15;1;1;HALF_EVEN)", ""},
        {"divs(0.25;1;1;HALF_EVEN)", ""},
        {"divs(0.35;1;1;HALF_EVEN)", ""},
        {"divs(0.45;1;1;HALF_EVEN)", ""},
        {"divs(1;3;2147483647;HALF_UP)", "scale too large to materialize → JDK text"},
        {"#", "── divide(MathContext): all 8 modes ──"},
        {"divmc(1;3;mc(5;UP))", ""},
        {"divmc(1;3;mc(5;DOWN))", ""},
        {"divmc(1;3;mc(5;CEILING))", ""},
        {"divmc(1;3;mc(5;FLOOR))", ""},
        {"divmc(1;3;mc(5;HALF_UP))", ""},
        {"divmc(1;3;mc(5;HALF_DOWN))", ""},
        {"divmc(1;3;mc(5;HALF_EVEN))", ""},
        {"divmc(1;3;mc(5;UNNECESSARY))", ""},
        {"divmc(-1;3;mc(5;CEILING))", ""},
        {"divmc(-1;3;mc(5;FLOOR))", ""},
        {"divmc(2;3;mc(1;HALF_UP))", ""},
        {"divmc(1;3;mcU)", "UNLIMITED → exact-or-throw"},
        {"divmc(10;3;mc(1;HALF_UP))", ""},
        {"divmc(20;3;mc(1;HALF_UP))", ""},
        {"divmc(1;4;mc(5;HALF_UP))", "0.25: fewer digits than requested"},
        {"divmc(100;4;mc(5;HALF_UP))", ""},
        {"divmc(\"1.00\";\"0.25\";mc(5;HALF_UP))", "preferred scale 2"},
        {"divmc(999;1;mc(3;HALF_UP))", ""},
        {"divmc(\"999.5\";1;mc(3;HALF_UP))", ""},
        {"divmc(10;4;mcU)", ""},
        {"divmc(1;3;D32)", ""},
        {"divmc(1;3;D64)", ""},
        {"divmc(2;3;mc(1;UNNECESSARY))", ""},
        {"divmc(\"0.001\";\"0.1\";mc(1;HALF_UP))", "preferred scale 1"},
        {"divmc(0;0;mc(5;HALF_UP))", "0/0 with a MathContext"},
        {"divmc(0;3;mc(5;HALF_UP))", "zero dividend"},
        {"divmc(\"0.00\";\"3\";mc(5;HALF_UP))", "zero dividend keeps the preferred scale"},
        {"divmc(\"2.0\";\"2\";mc(5;HALF_UP))", "exact quotient padded to the preferred scale"},
        {"divmc(\"1.00\";\"1\";mc(5;HALF_UP))", ""},
        {"divmc(\"1.00\";\"0.25\";mcU)", "UNLIMITED: preferred scale 0"},
        {"divmc(10;4;mc(1;HALF_UP))", ""},
        {"divmc(10;4;mc(2;HALF_EVEN))", ""},
        {"divmc(100;8;mc(3;HALF_UP))", ""},
        {"divmc(1;8;mc(2;DOWN))", ""},
        {"divmc(1;6;mc(1;HALF_UP))", ""},
        {"divmc(\"1999.5\";1;mc(3;HALF_UP))", "result scale below the preferred scale"},
        {"divmc(\"1.999\";1;mc(2;HALF_UP))", "rounding bump keeps 2.0"},
        {"#", "── divideToIntegralValue / remainder ──"},
        {"diviv(7.5;2)", "preferred scale 1 → 3.0"},
        {"diviv(\"12.345\";\"3.14159\")", ""},
        {"diviv(\"1E+5\";1)", "scale 0 → 100000"},
        {"diviv(10;3)", ""},
        {"diviv(-7;2)", ""},
        {"diviv(1;3)", ""},
        {"diviv(\"0.5\";\"0.3\")", ""},
        {"diviv(0;0)", "→ Division undefined"},
        {"diviv(1200;1)", "preferred scale 0"},
        {"diviv(\"1.20E+3\";1)", "preferred scale -1 strips one zero"},
        {"diviv(\"1E+5\";\"3\")", "no zeros to strip"},
        {"diviv(\"7.5\";\"0.5\")", "15"},
        {"diviv(1;4)", "0"},
        {"rem(10;3)", ""},
        {"rem(-10;3)", ""},
        {"rem(10;-3)", ""},
        {"rem(-10;-3)", ""},
        {"rem(7.5;2)", ""},
        {"rem(\"12.345\";\"3.14159\")", ""},
        {"rem(\"1.5\";\"0.4\")", ""},
        {"rem(5;5)", ""},
        {"rem(\"5.0\";2)", ""},
        {"rem(0;3)", ""},
        {"rem(0;0)", "→ Division undefined"},
        {"rem(-7.5;2)", ""},
        {"divs(0;0;2;HALF_UP)", "0/0 → / by zero"},
        {"div(-1;-8)", ""},
        {"div(1;-8)", ""},
        {"#", "── pow ──"},
        {"pow(2;10)", ""},
        {"pow(2;0)", "ONE (scale 0)"},
        {"pow(0;0)", ""},
        {"pow(1.5;2)", "scale doubles"},
        {"pow(-2;3)", ""},
        {"pow(10;3)", ""},
        {"pow(0.1;3)", ""},
        {"pow(2;-1)", "negative exponent → Invalid operation"},
        {"pow(2.0;-2)", ""},
        {"pow(10;10)", ""},
        {"pow(1.1;20)", "scale 20"},
        {"pow(0;5)", ""},
        {"pow(1;100)", ""},
        {"pow(\"1E-2147483647\";2)", "scale overflow"},
        {"powmc(2;10;mc(3;HALF_UP))", ""},
        {"powmc(1.1;20;mc(5;HALF_UP))", ""},
        {"powmc(2;0;mc(3;HALF_UP))", ""},
        {"powmc(2;100;mc(10;HALF_UP))", ""},
        {"powmc(2.0;3;mc(2;HALF_UP))", ""},
        {"powmc(2;-1;mc(5;HALF_UP))", "JDKREF: JDK 21 only — differs from the OpenJDK 11/17 libcore Android ships"},
        {"powmc(\"3.14159\";50;D64)", ""},
        {"powmc(9.99;3;mc(3;HALF_UP))", "rounding may bump the exponent"},
        {"#", "── sqrt(MathContext) ──"},
        {"sqrt(4;mc(5;HALF_UP))", ""},
        {"sqrt(9;mcU)", "perfect square with UNLIMITED"},
        {"sqrt(2;mcU)", "inexact with UNLIMITED → JDK text"},
        {"sqrt(2;mc(5;HALF_UP))", ""},
        {"sqrt(2;mc(10;HALF_EVEN))", ""},
        {"sqrt(0.04;mc(5;HALF_UP))", ""},
        {"sqrt(2.0;mc(5;HALF_UP))", ""},
        {"sqrt(-1;mc(5;HALF_UP))", ""},
        {"sqrt(-0.04;mc(5;HALF_UP))", ""},
        {"sqrt(0;mc(5;HALF_UP))", ""},
        {"sqrt(0.00;mc(5;HALF_UP))", "scale/2 = 1"},
        {"sqrt(2;mc(1;HALF_UP))", ""},
        {"sqrt(2;mc(1;UP))", ""},
        {"sqrt(2;D64)", ""},
        {"sqrt(3;D32)", ""},
        {"sqrt(1.0e-10;mc(5;HALF_UP))", ""},
        {"sqrt(\"1.7976931348623157E308\";mc(5;HALF_UP))", "154-digit integer root"},
        {"sqrt(1;mc(5;HALF_UP))", ""},
        {"sqrt(\"0.01\";mc(5;HALF_UP))", ""},
        {"sqrt(100;mc(2;HALF_UP))", ""},
        {"sqrt(2;mc(30;HALF_EVEN))", "30 digits"},
        {"sqrt(2.0;mc(3;HALF_UP))", ""},
        {"sqrt(0.0004;mc(5;HALF_UP))", "preferred scale 2"},
        {"sqrt(1.0e-7;mc(5;HALF_UP))", "odd scale → preferred scale 3"},
        {"sqrt(2;mc(1;DOWN))", ""},
        {"sqrt(2;mc(7;UP))", ""},
        {"sqrt(2;mc(7;DOWN))", ""},
        {"sqrt(2;mc(7;FLOOR))", ""},
        {"sqrt(2;mc(7;CEILING))", ""},
        {"sqrt(2;mc(7;UNNECESSARY))", ""},
        {"sqrt(99;mc(2;HALF_UP))", ""},
        {"sqrt(0.99;mc(1;HALF_UP))", "not padded to the preferred scale"},
        {"sqrt(9.99;mc(2;HALF_UP))", ""},
        {"sqrt(\"0.000001\";mc(5;HALF_UP))", "scale 6 → preferred 3"},
        {"#", "── round(MathContext): all modes ──"},
        {"round(2.5;mc(1;UP))", ""},
        {"round(2.5;mc(1;DOWN))", ""},
        {"round(2.5;mc(1;CEILING))", ""},
        {"round(2.5;mc(1;FLOOR))", ""},
        {"round(2.5;mc(1;HALF_UP))", ""},
        {"round(2.5;mc(1;HALF_DOWN))", ""},
        {"round(2.5;mc(1;HALF_EVEN))", ""},
        {"round(2.5;mc(1;UNNECESSARY))", ""},
        {"round(-2.5;mc(1;UP))", ""},
        {"round(-2.5;mc(1;DOWN))", ""},
        {"round(-2.5;mc(1;CEILING))", ""},
        {"round(-2.5;mc(1;FLOOR))", ""},
        {"round(-2.5;mc(1;HALF_UP))", ""},
        {"round(-2.5;mc(1;HALF_EVEN))", ""},
        {"round(123.456;mc(4;HALF_UP))", ""},
        {"round(123.456;mc(2;CEILING))", ""},
        {"round(123.456;mc(2;FLOOR))", ""},
        {"round(0.00950;mc(2;HALF_UP))", ""},
        {"round(100;mc(2;HALF_UP))", "trailing zeros stripped to the preferred scale"},
        {"round(100.00;mc(2;HALF_UP))", ""},
        {"round(999;mc(1;HALF_UP))", ""},
        {"round(123456789;mcU)", "UNLIMITED → unchanged"},
        {"round(1.50;mc(1;HALF_UP))", ""},
        {"round(1.50;mc(1;HALF_EVEN))", ""},
        {"round(2.50;mc(1;HALF_EVEN))", ""},
        {"round(0.0;mc(3;HALF_UP))", ""},
        {"round(0;mc(3;HALF_UP))", ""},
        {"round(-0.5;mc(1;CEILING))", "rounds to zero — no negative zero"},
        {"round(-0.5;mc(1;FLOOR))", ""},
        {"round(9.99;mc(2;HALF_UP))", "precision bump"},
        {"round(0.00999;mc(2;HALF_UP))", ""},
        {"round(-9.99;mc(2;HALF_UP))", ""},
        {"#", "── setScale ──"},
        {"setscale(1.55;1)", "UNNECESSARY by default → Rounding necessary"},
        {"setscale(1.50;1)", ""},
        {"setscale(1.5;2)", "up: pad zeros"},
        {"setscale(1.5;0)", ""},
        {"setscale(1;-2)", "negative scale"},
        {"setscale(123.456;1)", ""},
        {"setscalem(1.55;1;HALF_UP)", ""},
        {"setscalem(1.55;1;HALF_DOWN)", ""},
        {"setscalem(1.55;1;HALF_EVEN)", ""},
        {"setscalem(1.55;1;UP)", ""},
        {"setscalem(1.55;1;DOWN)", ""},
        {"setscalem(1.55;1;CEILING)", ""},
        {"setscalem(1.55;1;FLOOR)", ""},
        {"setscalem(1.55;1;UNNECESSARY)", ""},
        {"setscalem(-1.55;1;UP)", ""},
        {"setscalem(-1.55;1;CEILING)", ""},
        {"setscalem(-1.55;1;FLOOR)", ""},
        {"setscalem(-1.55;1;HALF_UP)", ""},
        {"setscalem(123.456;1;FLOOR)", ""},
        {"setscalem(15;-1;HALF_EVEN)", ""},
        {"setscalem(25;-1;HALF_EVEN)", ""},
        {"setscalem(0.0;0;HALF_UP)", ""},
        {"setscalem(1.5;5;HALF_UP)", ""},
        {"setscalem(123;-1;UNNECESSARY)", ""},
        {"setscalem(0.05;1;HALF_UP)", ""},
        {"setscalem(0.15;1;HALF_EVEN)", ""},
        {"setscalem(0.25;1;HALF_EVEN)", ""},
        {"setscalem(2.5;0;HALF_EVEN)", ""},
        {"setscalem(3.5;0;HALF_EVEN)", ""},
        {"setscalem(0.125;2;HALF_EVEN)", "exact half → even"},
        {"#", "── scale / precision / signum / unscaledValue ──"},
        {"scale(1.10)", ""},
        {"scale(1)", ""},
        {"scale(\"1E+10\")", ""},
        {"scale(ZERO)", ""},
        {"precision(0)", ""},
        {"precision(1.00)", ""},
        {"precision(\"1E+10\")", ""},
        {"precision(0.001)", ""},
        {"signum(-0.0)", ""},
        {"signum(-5.5)", ""},
        {"signum(5)", ""},
        {"signum(ZERO)", ""},
        {"signum(\"0.00\")", ""},
        {"precision(\"123.4500\")", "trailing zeros count"},
        {"scale(stz(1.2300))", "nested expression"},
        {"unscaled(\"-0.0\")", "BigInteger zero (no negative zero)"},
        {"unscaled(1.10)", "BigInteger"},
        {"unscaled(-1.10)", ""},
        {"unscaled(0)", ""},
        {"unscaled(\"1E+10\")", ""},
        {"unscaled(\"123456789012345678901234567890\")", "BigInteger beyond 64 bits"},
        {"unscaled(\"-92233720368547758080\")", "just beyond long range"},
        {"#", "── intValue / intValueExact / longValue / longValueExact ──"},
        {"intv(1.9)", "truncates"},
        {"intv(-1.9)", ""},
        {"intv(123.456)", ""},
        {"intexact(1.9)", "→ Rounding necessary"},
        {"intexact(123.0)", ""},
        {"intexact(\"2147483648\")", "→ Overflow"},
        {"intexact(-2147483648)", ""},
        {"intv(\"2147483648\")", "narrowing wraps like a Java cast"},
        {"intv(\"4294967296\")", ""},
        {"intv(\"4294967297\")", ""},
        {"intv(\"-4294967297\")", ""},
        {"longv(1.9)", ""},
        {"longexact(\"9223372036854775808\")", ""},
        {"longexact(\"9223372036854775807\")", ""},
        {"longexact(1.5)", ""},
        {"longv(\"18446744073709551617\")", "narrowing wraps"},
        {"longv(\"1.99\")", ""},
        {"#", "── doubleValue / floatValue ──"},
        {"dbl(1)", ""},
        {"dbl(0.1)", "exactly representable text → 0.1"},
        {"dbl(\"1E+10\")", ""},
        {"dbl(1.234567890123456789)", "rounds to nearest double"},
        {"dbl(\"1E+400\")", "→ Infinity"},
        {"dbl(\"-1E+400\")", ""},
        {"dbl(\"1E-400\")", "→ 0.0"},
        {"dbl(\"-1E-400\")", "→ -0.0"},
        {"dbl(\"1E-320\")", "subnormal"},
        {"dbl(\"9.999999999999999E-325\")", "below half-min-subnormal → 0.0"},
        {"flt(0.1)", ""},
        {"flt(\"1E+40\")", ""},
        {"flt(\"1E-50\")", ""},
        {"flt(3.4028236e38)", "just above Float.MAX_VALUE → Infinity"},
        {"flt(123.456)", ""},
        {"flt(-0.0)", ""},
        {"dbl(\"2.4703282292062327E-324\")", "just below half the min subnormal → 0.0"},
        {"dbl(\"2.4703282292062328E-324\")", "just above → 4.9E-324"},
        {"dbl(\"1E-325\")", ""},
        {"dbl(\"1E-1074\")", "far below the min subnormal 4.9E-324 → 0.0"},
        {"dbl(\"1E-1075\")", "far below the min subnormal → 0.0"},
        {"dbl(\"3E-1075\")", "far below the min subnormal → 0.0"},
        {"dbl(\"123456789012345678901234567890\")", "large but finite"},
        {"dbl(\"1.7976931348623157E308\")", "Double.MAX_VALUE"},
        {"dbl(\"1.7976931348623158E308\")", "just above → Infinity"},
        {"#", "── negate / abs / plus / minus ──"},
        {"neg(1.10)", ""},
        {"neg(-1.10)", ""},
        {"neg(0.0)", ""},
        {"abs(-1.10)", ""},
        {"abs(1.10)", ""},
        {"absmc(-1.2345;mc(2;HALF_UP))", ""},
        {"negmc(-1.2345;mc(2;HALF_UP))", ""},
        {"negmc(0.0;mc(1;HALF_UP))", ""},
        {"plus(1.10)", ""},
        {"#", "── compareTo / equals / hashCode ──"},
        {"cmp(2.0;2.00)", "compareTo == 0"},
        {"eq(2.0;2.00)", "equals == false"},
        {"eq(2.0;2.0)", ""},
        {"eq(0;0.0)", ""},
        {"cmp(0;0.0)", ""},
        {"cmp(-1;1)", ""},
        {"cmp(1;-1)", ""},
        {"cmp(1.5;1.25)", ""},
        {"cmp(\"1E+10\";\"10000000000\")", ""},
        {"cmp(-1.5;-1.25)", ""},
        {"cmp(1;-1)", ""},
        {"cmp(\"-1.25\";\"-1.5\")", ""},
        {"cmp(\"99999999999999999999\";\"100000000000000000000\")", "long magnitudes"},
        {"hash(ZERO)", "31*0 + 0"},
        {"hash(ONE)", ""},
        {"hash(TEN)", ""},
        {"hash(2.5)", ""},
        {"hash(-2.5)", ""},
        {"hash(2.50)", ""},
        {"hash(0.0)", ""},
        {"hash(\"1E+10\")", "31*10000000000 + (-10) as int"},
        {"hash(\"123456789012345678901234567890\")", "BigInteger.hashCode over 32-bit words"},
        {"hash(\"-123456789012345678901234567890\")", ""},
        {"hash(\"123456789012345678901234567890123456789\")", "39 digits / 4 words"},
        {"hash(\"18446744073709551616\")", "2^64 → words [1,0,0]"},
        {"hash(\"4294967296\")", "2^32 → words [1,0]"},
        {"hash(1.5)", "31*15 + 1"},
        {"hash(\"-1E+3\")", "31*(-1) + (-3)"},
        {"hash(\"123456789\")", ""},
        {"hash(\"2147483647\")", "31*MAX wraps in int arithmetic"},
        {"hash(\"1234567890123\")", "multi-word"},
        {"eq(ZERO;ZERO)", ""},
        {"eq(ZERO;0.00)", ""},
        {"eq(ONE;1.0)", ""},
        {"eq(\"1.0\";1.00)", ""},
        {"eq(\"0E-7\";\"0\")", ""},
        {"cmp(\"0E-7\";\"0\")", ""},
        {"eq(\"2.0\";\"2.0\")", ""},
        {"cmp(\"0.0000001\";\"0.00000009\")", "near the scientific boundary"},
        {"#", "── max / min ──"},
        {"max(2.0;2.00)", "equal values → returns this"},
        {"max(2.00;2.0)", ""},
        {"max(1;2)", ""},
        {"max(-1;-2)", ""},
        {"min(2.0;2.00)", ""},
        {"min(2.00;2.0)", ""},
        {"min(1;2)", ""},
        {"min(-1;-2)", ""},
        {"max(\"1E+2\";100.0)", ""},
        {"min(5;-5)", ""},
        {"#", "── movePointLeft / movePointRight ──"},
        {"mpl(1.234;2)", ""},
        {"mpl(1;1)", ""},
        {"mpr(1.234;2)", ""},
        {"mpr(1.234;0)", "n == 0 → same object"},
        {"mpl(1.234;-1)", "negative n reverses"},
        {"mpr(1.234;-1)", ""},
        {"mpr(\"1E+10\";0)", ""},
        {"mpl(0;3)", ""},
        {"#", "── stripTrailingZeros ──"},
        {"stz(1.2300)", ""},
        {"stz(1.00)", ""},
        {"stz(0.00)", "zero → BigDecimal.ZERO (JDK 8+)"},
        {"stz(-0.0)", ""},
        {"stz(100)", "→ 1E+2"},
        {"stz(1000.0)", ""},
        {"stz(0.0100)", ""},
        {"stz(\"1.0E+3\")", ""},
        {"stz(ZERO)", ""},
        {"stz(ONE)", ""},
        {"stz(600.0)", ""},
        {"stz(1230)", ""},
        {"stz(\"0.000\")", ""},
        {"stz(7)", ""},
        {"#", "── toString / toPlainString layouts ──"},
        {"tostr(\"1E+10\")", ""},
        {"tostr(\"1.00E-3\")", "adjusted exponent -3 → plain"},
        {"tostr(0.00001)", "adjusted -5 → plain"},
        {"tostr(\"1E-5\")", ""},
        {"tostr(\"1E-6\")", "adjusted -6 → still plain"},
        {"tostr(\"1E-7\")", "adjusted -7 → scientific"},
        {"tostr(\"-0.0\")", ""},
        {"tostr(1234567.89)", "adjusted 6 → plain"},
        {"tostr(12345678.9)", "adjusted 7 → scientific"},
        {"tostr(9999999.0)", ""},
        {"tostr(\"10000000\")", ""},
        {"tostr(\"10000000.0\")", ""},
        {"tostr(0.001)", ""},
        {"tostr(0.0001)", ""},
        {"tostr(1.2345e-3)", ""},
        {"tostr(1.23456789e-7)", ""},
        {"tostr(\"-1.5E+3\")", ""},
        {"tostr(\"-1.5E+10\")", ""},
        {"tostr(\"1.2345E+10\")", ""},
        {"tostr(\"0E-7\")", "zero with a large scale"},
        {"tostr(\"0E+2\")", ""},
        {"tostr(\"-0E+2\")", "BigDecimal has no negative zero"},
        {"plain(\"1E+10\")", ""},
        {"plain(\"1E-5\")", ""},
        {"plain(\"1E+7\")", ""},
        {"plain(\"-1.5E+10\")", ""},
        {"plain(1.10)", ""},
        {"plain(\"1.00E-3\")", ""},
        {"plain(ZERO)", ""},
        {"plain(\"0E-7\")", ""},
        {"plain(\"0E+2\")", ""},
        {"tostr(1234567890123456789.123)", ""},
        {"tostr(\"-123.456\")", ""},
        {"tostr(\"1.2345\")", ""},
        {"tostr(\"12345678901234567890.5\")", "no upper bound for plain notation"},
        {"tostr(\"0.1E+1\")", "scale 1, adjusted 0 → plain 1"},
        {"tostr(\"0.01E+2\")", "scale 2, adjusted 0 → plain"},
        {"tostr(\"123E-2147483647\")", "maximum scale"},
        {"tostr(\"1E+2147483647\")", "maximum negative scale"},
        {"#", "── MathContext ──"},
        {"mcprec(mc(5;HALF_UP))", ""},
        {"mcprec(mcU)", ""},
        {"mcprec(D32)", ""},
        {"mcprec(D64)", ""},
        {"mcprec(D128)", ""},
        {"mcrmode(D64)", ""},
        {"mcrmode(D32)", ""},
        {"mcrmode(D128)", ""},
        {"mcrmode(mc(5;CEILING))", ""},
        {"mcrmode(mc(5;UNNECESSARY))", ""},
        {"mctostr(mc(5;HALF_UP))", ""},
        {"mctostr(mcU)", ""},
        {"mctostr(D32)", ""},
        {"mceq(mc(5;HALF_UP);mc(5;HALF_UP))", ""},
        {"mceq(mc(5;HALF_UP);mc(5;HALF_DOWN))", ""},
        {"mceq(D64;mc(16;HALF_EVEN))", ""},
        {"mceq(mcU;mc(0;HALF_UP))", ""},
        {"mceq(D32;mc(7;HALF_EVEN))", "DECIMAL32 = 7 digits HALF_EVEN"},
        {"mceq(D128;mc(34;HALF_EVEN))", ""},
        {"mceq(mc(5;HALF_UP);mc(6;HALF_UP))", "false"},
        {"mchash(mc(5;HALF_UP))", "JDKREF: JDK 19+ hash; OpenJDK<=18 / Android use precision + 31*ordinal"},
        {"mchash(D64)", "JDKREF: JDK 21 only — differs from the OpenJDK 11/17 libcore Android ships"},
        {"mchash(D128)", "JDKREF: JDK 21 only — differs from the OpenJDK 11/17 libcore Android ships"},
        {"mchash(mcU)", "JDKREF: JDK 21 only — differs from the OpenJDK 11/17 libcore Android ships"},
        {"mc(-1)", "→ IllegalArgumentException Digits < 0"},
        {"mc(0)", "precision 0 = UNLIMITED"},
        {"mcs(\"7 HALF_EVEN\")", "JDKREF: JDK 21 only — differs from the OpenJDK 11/17 libcore Android ships"},
        {"mcs(\"0\")", "JDKREF: JDK 21 only — differs from the OpenJDK 11/17 libcore Android ships"},
        {"mcs(\"bogus\")", "JDKREF: JDK 21 only — differs from the OpenJDK 11/17 libcore Android ships"},
        {"mcs(\"5 BOGUS\")", "JDKREF: JDK 21 only — differs from the OpenJDK 11/17 libcore Android ships"},
        {"mcs(\"-1 HALF_UP\")", "JDKREF: JDK 21 only — differs from the OpenJDK 11/17 libcore Android ships"},
        {"#", "── RoundingMode ──"},
        {"rmval(\"UP\")", ""},
        {"rmval(\"DOWN\")", ""},
        {"rmval(\"CEILING\")", ""},
        {"rmval(\"FLOOR\")", ""},
        {"rmval(\"HALF_UP\")", ""},
        {"rmval(\"HALF_DOWN\")", ""},
        {"rmval(\"HALF_EVEN\")", ""},
        {"rmval(\"UNNECESSARY\")", ""},
        {"rmval(\"FOO\")", "→ IllegalArgumentException"},
        {"rmval(\"half_up\")", "names are case-sensitive"},
        {"#", "── scale overflow boundaries ──"},
        {"mul(\"1E-2000000000\";\"1E-2000000000\")", "scale sum overflows int"},
        {"add(\"1E-2147483647\";\"1E-2147483647\")", "no overflow (same scale)"},
        {"setscale(1;-2147483648)", "scale = Integer.MIN_VALUE is legal in the JDK"},
        {"mul(\"1E+2000000000\";\"1E+2000000000\")", "negative-scale overflow"},
        {"#", "── end ──"},
    };

    public static void main(String[] args) {
        java.io.PrintStream out = new java.io.PrintStream(new java.io.FileOutputStream(
                java.io.FileDescriptor.out), true, java.nio.charset.StandardCharsets.UTF_8);
        out.println("# oracle: java.math.BigDecimal truth table — generated by BigDecimalOracle.java");
        out.println("# java.version=" + System.getProperty("java.version")
                + " java.runtime.version=" + System.getProperty("java.runtime.version")
                + " vm=" + System.getProperty("java.vm.name")
                + " vendor=" + System.getProperty("java.vendor")
                + " os=" + System.getProperty("os.name") + "-" + System.getProperty("os.arch"));
        out.println("# columns: id <TAB> expression <TAB> expected   (expected = toString of the result,");
        out.println("#           or EXCEPTION|<SimpleClassName>|<getMessage()>)");
        out.println("# NOTE: rows whose id starts with 'jdkref' record JDK-21-only behavior that differs from");
        out.println("#       the OpenJDK 11/17 libcore Android ships; the C++ battery lists but does not evaluate them.");
        int n = 0;
        int nref = 0;
        for (String[] row : ROWS) {
            if (row[0].startsWith("#")) {
                out.println("# " + row[0].substring(1));
                continue;
            }
            boolean ref = row.length > 1 && row[1].startsWith("JDKREF:");
            if (ref) ++nref; else ++n;
            String id = ref ? String.format("jdkref%03d", nref) : String.format("bd%03d", n);
            out.println(id + "\t" + row[0] + "\t" + run(row[0]));
        }
        out.println("# rows=" + n + " jdkref=" + nref
                + "  (bd* = evaluated by the C++ battery; jdkref* = JDK-21-only behavior, reference only)");
        out.flush();
        out.checkError();
    }
}
