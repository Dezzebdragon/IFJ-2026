import ifj26.*
case class Point(x: Int, y: Int)
def f(x: Int | String, p: Point): Int | Unit =
  return 1
@main def main(): Unit =
  f(1, Point(1, 2))
