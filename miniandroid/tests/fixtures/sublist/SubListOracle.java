import java.util.*;
/** OpenJDK reference for sublist_view_law_test: the same operation sequence,
 *  printed as "<step>=<value>" rows. Run: javac -d /tmp/slo SubListOracle.java && java -cp /tmp/slo SubListOracle */
public class SubListOracle {
    static List<String> of(List<String> l) { StringBuilder b = new StringBuilder("["); for (int i = 0; i < l.size(); i++) { if (i > 0) b.append(","); b.append(l.get(i)); } return List.of(b.append("]").toString()); }
    public static void main(String[] a) {
        List<String> p = new ArrayList<>(List.of("a", "b", "c", "d", "e"));
        System.out.println("parent.size=" + p.size());
        List<String> v = p.subList(1, 4);
        System.out.println("view.size=" + v.size());
        System.out.println("view.get0=" + v.get(0) + " view.get2=" + v.get(2));
        v.set(1, "B");
        System.out.println("after set: view[1]=" + v.get(1) + " parent[2]=" + p.get(2) + " parent=" + of(p));
        v.add("x");
        System.out.println("after add: view.size=" + v.size() + " parent.size=" + p.size() + " parent[4]=" + p.get(4) + " parent=" + of(p));
        v.remove(0);
        System.out.println("after remove(0): view=" + of(v) + " parent=" + of(p));
        List<String> n = v.subList(1, 3);
        System.out.println("nested=" + of(n));
        n.clear();
        System.out.println("after nested clear: nested.size=" + n.size() + " view=" + of(v) + " parent=" + of(p));
        for (int[] r : new int[][] {{-1, 2}, {2, 1}, {0, 99}}) {
            try { p.subList(r[0], r[1]); System.out.println("subList(" + r[0] + "," + r[1] + ")=ok"); }
            catch (RuntimeException e) { System.out.println("subList(" + r[0] + "," + r[1] + ")=" + e.getClass().getSimpleName()); }
        }
        System.out.println("subList(0,3)=" + of(p.subList(0, 3)));
    }
}
