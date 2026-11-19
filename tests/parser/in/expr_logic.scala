import ifj26.*

@main def main(): Unit =
  val p = true
  val q = false
  val r = !p && q || p && !q
  val s = !!p
  val t = p || q && p
