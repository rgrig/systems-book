import java.util.*;

public class Clock {
  public static void main(String[] args) {
    Scanner scan = new Scanner(System.in);
    int size = scan.nextInt();
    int[] page = new int[size]; // which page is in each frame
    boolean[] accessed = new boolean[size];
    Map<Integer, Integer> frameOf = new HashMap<>(); // the page table
    int hand = 0;
    int N = scan.nextInt();
    int faults = 0;
    for (int i = 0; i < N; ++i) {
      int x = scan.nextInt();
      Integer frame = frameOf.get(x);
      if (frame == null) {
        ++faults;
        if (frameOf.size() < size) {
          frame = frameOf.size(); // there is a free frame
        } else {
          while (accessed[hand]) {
            accessed[hand] = false;
            hand = (hand + 1) % size;
          }
          frame = hand;
          hand = (hand + 1) % size;
          frameOf.remove(page[frame]);
        }
        page[frame] = x;
        frameOf.put(x, frame);
      }
      accessed[frame] = true; // in reality, done by hardware
    }
    System.out.printf("%d\n", faults);
  }
}
