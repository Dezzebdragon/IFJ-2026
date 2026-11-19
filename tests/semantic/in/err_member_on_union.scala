import ifj26.*

case class P(x: Int, y: Double)

def f(p: P | Int): Int =
  p.x

@main
def main(): Unit =
  val ok = 0
