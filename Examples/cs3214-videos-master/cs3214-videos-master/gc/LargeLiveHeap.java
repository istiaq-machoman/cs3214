public class LargeLiveHeap
{
    public static void main(String []av) {
        int numLive = Integer.parseInt(av[0]);
        int numAllocations = Integer.parseInt(av[1]);

        byte[][] l = new byte[numLive][];
        for (int i = 0; i < numAllocations; i++)
            l[i % numLive] = new byte[100000];
    }
}
