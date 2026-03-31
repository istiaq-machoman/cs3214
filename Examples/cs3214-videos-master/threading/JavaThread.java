public class JavaThread
{
  static class Example implements Runnable {
    String msg;
    int result;
    Example(String msg) { this.msg = msg; }

    @Override
    public void run() {
      System.out.println(msg); 
      result = 42;
    }
  }

  public static void main(String []av) 
          throws Exception 
  {
    var example = new Example("Hello Thread");
    Thread t = new Thread(example);
    t.start();
    t.join();
    System.out.println(example.result);
  }
}
