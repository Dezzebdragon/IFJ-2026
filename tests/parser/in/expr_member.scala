import ifj26.*

case class Point(x: Int, y: Int)

@main def main(): Unit =
  val p = Point(1, 2)
  val s = p.x + p.y * 2
