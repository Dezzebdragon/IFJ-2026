import ifj26.*

case class Point(x: Int, y: Int)

@main def main(): Unit =
  val p = Point(3, 4)
  val a = p.x
  val b = p.y
  print(a)
  print(b)
  print("\n")
