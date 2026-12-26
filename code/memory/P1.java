import java.util.*;
public class P1 {
  public static void main(String[] args) {
    Scanner scan = new Scanner(System.in);
    int n = scan.nextInt();
    int[] x = new int[n];
    for (int i = 0; i < n; ++i) x[i] = scan.nextInt();
    int j = scan.nextInt();
    System.out.printf("%d\n", x[j]);
  }
}
