/* Java has support as well. 
 * It's typed (via generics), but it's more awkward in using
 * a .get()/.set() API
 */
public class ThreadLocalDemo {
    public static void main(String []av) {
        int N = 3;

        final ThreadLocal<Integer> x = new ThreadLocal<Integer>() {
            protected Integer initialValue() { 
                // for each thread, the initial value of this thread-local
                return 42; 
            }
        };

        for (int i = 0; i < N; i++) {
            final int k = i;
            (new Thread() {
                public void run() {
                    for (int i = 0; i < 3; i++) {
                        System.out.printf("thread=%d x=%d%n", k, x.get());
                        x.set(x.get() + 1);     // x++
                    }
                }
            }).start();
        }
    }
}
