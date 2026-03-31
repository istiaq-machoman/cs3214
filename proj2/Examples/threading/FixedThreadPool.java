import java.util.concurrent.*;
public class FixedThreadPool
{ static final int N = 8;
  public static void main(String []av) throws Exception {
    ExecutorService ex = Executors.newFixedThreadPool(3);
    Future<?> f[] = new Future<?>[N];
    for (int i = 0; i < N; i++) {
      final int j = i;
      f[i] = ex.submit(new Callable<String>() {
        public String call() {
          return "Future #" + j + " brought to you by " 
                            + Thread.currentThread();
        }
      });
    }
    for (int i = 0; i < N; i++)
      System.out.println(f[i].get());
    ex.shutdown();
  }
}
